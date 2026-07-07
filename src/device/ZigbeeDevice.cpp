#include "device/ZigbeeDevice.h"

#include <future>
#include <set>

#include "device/expose/ExposeParser.h"
#include "database/DeviceDAO.h"
#include "controller/ControllerBase.h"
#include "insight/InsightManager.h"

namespace {
// 번역 blob(translated)의 "label"/"description" 문자열 leaf를 영문 트리(live)의
// 동일 위치에 복사한다. 구조가 일치하는 경우에만 재귀하며, 불일치 항목은 스킵한다
// (z2m 재스냅샷으로 attributes 구조가 바뀌어도 안전).
void OverlayTranslatable(nlohmann::json& live, const nlohmann::json& translated) {
    if (live.is_object() && translated.is_object()) {
        for (auto& [key, liveVal] : live.items()) {
            auto it = translated.find(key);
            if (it == translated.end())
                continue;
            if ((key == "label" || key == "description")
                && liveVal.is_string() && it->is_string()) {
                liveVal = *it;
            } else if (liveVal.is_structured() && it->is_structured()) {
                OverlayTranslatable(liveVal, *it);
            }
        }
    } else if (live.is_array() && translated.is_array()) {
        const size_t n = std::min(live.size(), translated.size());
        for (size_t i = 0; i < n; ++i)
            OverlayTranslatable(live[i], translated[i]);
    }
}

// persist/restore용 Type <-> string 변환 (GROUP 포함 무손실).
std::string zigbeeTypeToPersistString(zigbee::device::Type t) {
    switch (t) {
        case zigbee::device::Type::COORDINATOR: return "Coordinator";
        case zigbee::device::Type::ROUTER:      return "Router";
        case zigbee::device::Type::ENDDEVICE:   return "EndDevice";
        case zigbee::device::Type::GREENPOWER:  return "GreenPower";
        case zigbee::device::Type::GROUP:       return "Group";
        default:                                return "Unknown";
    }
}
zigbee::device::Type zigbeeTypeFromString(const std::string& s) {
    if (s == "Coordinator") return zigbee::device::Type::COORDINATOR;
    if (s == "Router")      return zigbee::device::Type::ROUTER;
    if (s == "EndDevice")   return zigbee::device::Type::ENDDEVICE;
    if (s == "GreenPower")  return zigbee::device::Type::GREENPOWER;
    if (s == "Group")       return zigbee::device::Type::GROUP;
    return zigbee::device::Type::UNKNOWN;
}
} // namespace

ZigbeeDevice::ZigbeeDevice(const nlohmann::json& z2mDeviceJsonData)
    : DeviceBase(z2mDeviceJsonData.value("ieee_address", std::string{})) {
    _protocolType = "Zigbee";
    
    // 저장된 device name, location을 DB에서 읽어와서 restore
    auto deviceData = DeviceDAO::GetInstance().GetDeviceByDeviceId(_deviceId);
    if (deviceData.has_value()) {
        if (!deviceData->deviceName.empty()) {
            _deviceName = deviceData->deviceName;
            LOG("Restored device name: %s -> %s", _deviceId.c_str(), _deviceName.c_str());
        }
        if (deviceData->locationId != 0) {
            _locationId = deviceData->locationId;
            LOG("Restored device location: %s -> locationId %llu", _deviceId.c_str(), static_cast<unsigned long long>(_locationId));
        }
    }

    updateProperties(z2mDeviceJsonData);
    // 이미 인터뷰 완료 상태로 들어온 기기(재조인 등)는 곧바로 다음 단계로 전이한다.
    maybeAdvanceFromInterview(z2mDeviceJsonData);
}

ZigbeeDevice::ZigbeeDevice(const devicedb::DeviceSnapshot& snap)
    : DeviceBase(snap.deviceId) {
    _protocolType = snap.protocolType.empty() ? "Zigbee" : snap.protocolType;
    _ieeeAddr     = snap.deviceId;

    // 사용자 데이터(name/location)는 스냅샷에 포함되어 있다.
    if (!snap.deviceName.empty()) _deviceName = snap.deviceName;
    _locationId = snap.locationId;

    _type        = zigbeeTypeFromString(snap.type);
    _model       = snap.model;
    _vendor      = snap.vendor;
    _description = snap.description;
    _supportsOta = snap.supportsOta;
    if (!snap.powerSource.empty()) _powerSource = snap.powerSource;

    // z2m 경로가 채우던 비-휘발성 멤버 기본 초기화(헤더에 기본값 없음).
    _networkAddress = 0;
    _disabled       = false;
    _isSupported    = true;

    // exposes 복원: endpointId="" 는 device 전역, 그 외는 named endpoint로 분류.
    _deviceExposes.clear();
    _endpointObjects.clear();
    std::map<std::string, std::map<std::string, jivi::model::Expose>> endpointExposes;
    for (const auto& r : snap.exposes) {
        jivi::model::Expose e;
        e.type        = r.exposeType;
        e.property    = r.property;
        e.label       = r.label;
        e.description = r.description;
        e.access      = r.access;
        e.role        = r.role;
        e.endpoint    = r.endpointId;
        e.attributes  = nlohmann::json::parse(r.attributesJson, /*cb=*/nullptr, /*allow_exceptions=*/false);
        if (e.attributes.is_discarded()) e.attributes = nlohmann::json::object();

        std::string key = e.property.empty() ? e.label : e.property;
        if (key.empty()) continue;
        if (r.endpointId.empty()) _deviceExposes[key] = std::move(e);
        else endpointExposes[r.endpointId][key] = std::move(e);
    }
    for (auto& [epId, exposesMap] : endpointExposes) {
        _endpointObjects[epId] = std::make_unique<DeviceEndpoint>(epId, _deviceId, std::move(exposesMap));
    }

    // registrationState 저장값 그대로 복원. 객체가 아직 공유되기 전이므로 직접 멤버 세팅
    // (SetRegistrationState는 값 변경 시 DB write/이벤트를 유발하므로 복원 경로에선 쓰지 않는다).
    if (!snap.registrationState.empty()) _registrationState = snap.registrationState;

    // 휘발성(_state/_online/_lastSeen/_linkQuality)은 기본값 유지. z2m 연결 시 채워진다.
    // maybeAdvanceFromInterview/requestInsightAnalysis/requestGetAllState 는 호출하지 않는다.
}

ZigbeeDevice::~ZigbeeDevice() {

}

void ZigbeeDevice::updateProperties(const nlohmann::json& z2mDeviceJsonData) {
    std::string typeStr = z2mDeviceJsonData.value("type", std::string{});
    if (typeStr == "Coordinator") {
        _type = zigbee::device::Type::COORDINATOR;
    } else if (typeStr == "Router") {
        _type = zigbee::device::Type::ROUTER;
    } else if (typeStr == "EndDevice") {
        _type = zigbee::device::Type::ENDDEVICE;
    } else if (typeStr == "GreenPower") {
        _type = zigbee::device::Type::GREENPOWER;
    } else if (typeStr == "Group") {
        _type = zigbee::device::Type::GROUP;
    } else {
        _type = zigbee::device::Type::UNKNOWN;
    }


    _disabled = jsonHasValue(z2mDeviceJsonData, "disabled") ? z2mDeviceJsonData["disabled"].get<bool>() : true;
    _isSupported = jsonHasValue(z2mDeviceJsonData, "supported") ? z2mDeviceJsonData["supported"].get<bool>() : false;
    _friendlyName = z2mDeviceJsonData.value("friendly_name", std::string{});
    _ieeeAddr = z2mDeviceJsonData.value("ieee_address", std::string{});
    _deviceId = _ieeeAddr;
    _networkAddress = static_cast<uint16_t>(z2mDeviceJsonData.value("network_address", 0));
    bool interviewCompleted = jsonHasValue(z2mDeviceJsonData, "interview_completed") ? z2mDeviceJsonData["interview_completed"].get<bool>() : false;

    if(_type != zigbee::device::Type::UNKNOWN || interviewCompleted){ // unknown인 경우, interview 중인 경우에 아래 데이터는 할당하지 않음.
        nlohmann::json definition = jsonHasValue(z2mDeviceJsonData, "definition") ? z2mDeviceJsonData["definition"] : nlohmann::json::object();

        nlohmann::json exposesJson = jsonHasValue(definition, "exposes") ? definition["exposes"] : nlohmann::json::array();
        nlohmann::json optionsJson = jsonHasValue(definition, "options") ? definition["options"] : nlohmann::json::array();
        BuildEndpoints(exposesJson, optionsJson);

        // Definition의 나머지 필드들을 직접 변수로 저장
        _description = definition.value("description", std::string{});
        _model = definition.value("model", std::string{});
        _vendor = definition.value("vendor", std::string{});
        _supportsOta = jsonHasValue(definition, "supports_ota") ? definition["supports_ota"].get<bool>() : false;

        _dateCode = jsonHasValue(z2mDeviceJsonData, "date_code") ? std::make_optional(z2mDeviceJsonData["date_code"].get<std::string>()) : std::nullopt;
        _modelId = jsonHasValue(z2mDeviceJsonData, "model_id") ? std::make_optional(z2mDeviceJsonData["model_id"].get<std::string>()) : std::nullopt;
        _manufacturerName = jsonHasValue(z2mDeviceJsonData, "manufacturer") ? std::make_optional(z2mDeviceJsonData["manufacturer"].get<std::string>()) : std::nullopt;
        _powerSource = jsonHasValue(z2mDeviceJsonData, "power_source") ? std::make_optional(z2mDeviceJsonData["power_source"].get<std::string>()) : std::nullopt;
        
        if(_type != zigbee::device::Type::COORDINATOR && _type != zigbee::device::Type::GROUP) {
            requestGetAllState();
        }

        // definition이 채워진 시점에 base 스냅샷을 DB에 persist(z2m 미연결 시 복원 소스).
        persistSnapshot();
    }
}

void ZigbeeDevice::update(const nlohmann::json& z2mDeviceJsonData) {
    // 네트워크 주소 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "network_address")) {
        setNetworkAddress(static_cast<uint16_t>(z2mDeviceJsonData["network_address"].get<int>()));
    }
    // 비활성화 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "disabled")) {
        setDisabled(z2mDeviceJsonData["disabled"].get<bool>());
    }

    maybeAdvanceFromInterview(z2mDeviceJsonData);
}

void ZigbeeDevice::maybeAdvanceFromInterview(const nlohmann::json& z2mDeviceJsonData) {
    // interviewing 상태에서만 완료를 감지한다(상태 자체가 1회 전이 가드 역할).
    if (GetRegistrationState() != device::regstate::INTERVIEWING) return;

    bool completed = jsonHasValue(z2mDeviceJsonData, "interview_completed")
                     && z2mDeviceJsonData["interview_completed"].get<bool>();
    bool interviewingOff = jsonHasValue(z2mDeviceJsonData, "interviewing")
                           && !z2mDeviceJsonData["interviewing"].get<bool>();
    if (!completed && !interviewingOff) return;

    updateProperties(z2mDeviceJsonData);
    SetRegistrationState(device::regstate::INSIGHTING);
    // 1차 분석(번역+이름추천)을 백그라운드 워커에 요청한다. 즉시 반환되며,
    // 워커가 완료 시 ready -> (2차) -> done 으로 전이시킨다.
    InsightManager::GetInstance().RequestInsightServiceTrans(_deviceId);
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

jivi::model::Device ZigbeeDevice::GetJiviModelDevice(const std::string& locale) const {
    jivi::model::Device d;
    d.protocolType = _protocolType;
    d.deviceId     = _deviceId;
    d.name         = _deviceName;

    switch (_type) {
        case zigbee::device::Type::COORDINATOR: d.type = "Coordinator"; break;
        case zigbee::device::Type::ROUTER:      d.type = "Router";      break;
        case zigbee::device::Type::ENDDEVICE:   d.type = "EndDevice";   break;
        case zigbee::device::Type::GREENPOWER:  d.type = "GreenPower";  break;
        default:                                d.type = "Unknown";     break;
    }

    d.description        = _description;
    d.model              = _model;
    d.vendor             = _vendor;
    d.powerSource        = _powerSource.value_or("");
    d.registrationState  = GetRegistrationState();
    d.supportsOta        = _supportsOta;
    d.online             = _online;
    d.locationId         = _locationId;
    d.lastSeen           = _lastSeen;
    d.linkQuality        = _linkQuality;

    // locale overlay 준비. locale이 비어있으면 DAO 조회 0회(영문 그대로).
    // 번역 blob(번역된 device-info 트리)을 1회 조회해 device description 오버레이 및
    // expose lookup(endpoint\x1fproperty -> 번역된 expose json)을 구성한다.
    std::optional<nlohmann::json> localeInfo;
    std::map<std::string, const nlohmann::json*> exposeLocale;
    if (!locale.empty()) {
        localeInfo = DeviceDAO::GetInstance().GetDeviceLocaleInfo(_deviceId, locale);
        if (localeInfo.has_value() && localeInfo->is_object()) {
            if (localeInfo->contains("description") && (*localeInfo)["description"].is_string()) {
                const auto& desc = (*localeInfo)["description"].get_ref<const std::string&>();
                if (!desc.empty()) d.description = desc;
            }
            if (localeInfo->contains("exposes") && (*localeInfo)["exposes"].is_array()) {
                for (const auto& ex : (*localeInfo)["exposes"]) {
                    if (!ex.contains("property") || !ex["property"].is_string())
                        continue;
                    std::string key = ex.value("endpoint", std::string())
                                    + std::string(1, '\x1f') + ex["property"].get<std::string>();
                    exposeLocale[key] = &ex;
                }
            }
        }
    }

    // expose priority overlay(Insight 2차 결과). locale과 무관하게 항상 합쳐 요청 payload에 포함한다.
    auto exposePriority = DeviceDAO::GetInstance().GetExposePriorityMap(_deviceId);

    // 모든 expose를 1depth로 평탄화하고, 노출된 property를 단일 state로 합친다.
    // endpoint에 속한 expose는 endpoint 필드를 보유한다(BuildEndpoints에서 설정).
    nlohmann::json deviceState = nlohmann::json::object();
    auto appendExpose = [&](jivi::model::Expose expose, const std::string& key) {
        // locale 번역이 있으면 label/description 오버레이(없으면 영문 fallback).
        if (!locale.empty()) {
            auto it = exposeLocale.find(expose.endpoint + std::string(1, '\x1f') + expose.property);
            if (it != exposeLocale.end()) {
                const nlohmann::json& tr = *it->second;
                if (tr.contains("label") && tr["label"].is_string()
                    && !tr["label"].get_ref<const std::string&>().empty())
                    expose.label = tr["label"].get<std::string>();
                if (tr.contains("description") && tr["description"].is_string()
                    && !tr["description"].get_ref<const std::string&>().empty())
                    expose.description = tr["description"].get<std::string>();
                // 중첩 attributes(presets 등)의 label/description 깊은 오버레이.
                if (tr.contains("attributes"))
                    OverlayTranslatable(expose.attributes, tr["attributes"]);
            }
        }
        // priority overlay 적용(있으면). 키는 locale overlay와 동일.
        {
            auto pit = exposePriority.find(expose.endpoint + std::string(1, '\x1f') + expose.property);
            if (pit != exposePriority.end())
                expose.priority = pit->second;
        }
        const std::string prop = expose.property.empty() ? key : expose.property;
        if (!prop.empty() && _state.contains(prop))
            deviceState[prop] = _state[prop];
        d.exposes.push_back(std::move(expose));
    };

    for (const auto& [key, expose] : _deviceExposes)
        appendExpose(expose, key);

    // endpoint가 존재할 때만 endpoints가 채워진다(name/locationId 등 관리 정보만).
    for (const auto& [endpointId, endpointObj] : _endpointObjects) {
        (void)endpointId;
        if (!endpointObj) continue;
        for (const auto& [key, expose] : endpointObj->GetExposes())
            appendExpose(expose, key);
        d.endpoints.push_back(endpointObj->BuildEndpoint());
    }
    d.state = deviceState;

    return d;
}

std::vector<std::string> ZigbeeDevice::GetEndpointIds() const {
    std::vector<std::string> ids;
    for (const auto& [id, _] : _endpointObjects)
        ids.push_back(id);
    return ids;
}

void ZigbeeDevice::setNetworkAddress(uint16_t networkAddress) {
    if(_networkAddress != networkAddress) {
        _networkAddress = networkAddress;
        LOG("%s - Network Address Updated: %d", _deviceId.c_str(), _networkAddress);
    }
}

void ZigbeeDevice::setDisabled(bool disabled) {
    if(_disabled != disabled) {
        _disabled = disabled;
        LOG("Disabled Updated: %d", _disabled);
    }
}

void ZigbeeDevice::updateState(const std::string& stateJsonString) {
    nlohmann::json receivedState = nlohmann::json::parse(stateJsonString, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (receivedState.is_discarded()) {
        ERROR("JSON Parse Error: %s", stateJsonString.c_str());
        return;
    }

    // receivedState와 _state를 비교하여 변경된 값 확인.
    // 단, momentary 이벤트(action 등)는 값이 같아도 매번 발행해야 하므로 항상 포함한다.
    nlohmann::json updatedStates = nlohmann::json::object();
    for (auto it = receivedState.begin(); it != receivedState.end(); ++it) {
        const std::string& key = it.key();
        const nlohmann::json& value = it.value();
        const bool isEvent = isEventProperty(key);
        // 이벤트이거나, _state에 해당 key가 없거나, 값이 다른 경우
        if(isEvent || !_state.contains(key) || _state[key] != value) {
            updatedStates[key] = value;
            _state[key] = value; // 이벤트도 마지막 값 보관(무해). isEvent가 항상-발행을 보장.
        }
    }

    _linkQuality = jsonHasValue(_state, "linkquality") ? static_cast<uint8_t>(_state["linkquality"].get<int>()) : 0;
    _lastSeen = static_cast<uint32_t>(std::time(nullptr));

    // state는 device 레벨 단일 객체이므로, 변경분 중 노출된 property만 모아 1회 발행한다.
    // (property는 device 내 고유하므로 endpoint 구분 없이 평탄화 발행)
    nlohmann::json notify = nlohmann::json::object();
    for (auto it = updatedStates.begin(); it != updatedStates.end(); ++it)
        if (findExpose(it.key())) notify[it.key()] = it.value();
    if (!notify.empty() && ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("StateChanged",
            {{"deviceId", _deviceId}, {"state", notify}});
}

bool ZigbeeDevice::jsonHasValue(const nlohmann::json& json, const std::string& key) {
    return json.contains(key) && !json[key].is_null();
}

bool ZigbeeDevice::isEventProperty(const std::string& key) const {
    // z2m의 momentary 이벤트 property. "action"은 버튼/리모컨/씬 컨트롤러의 보편적 트리거로,
    // 값이 동일해도(같은 "single" 반복) 매번 발행돼야 한다. 다른 momentary가 확인되면 추가.
    static const std::set<std::string> kEventProperties = {"action"};
    return kEventProperties.count(key) > 0;
}

void ZigbeeDevice::requestGetAllState() {
    // 디바이스의 모든 상태 정보 요청
    std::string topic = "zigbee2mqtt/" + _friendlyName + "/get";
    std::string message = "{\"state\":\"\"}";
    _mqttAdapter.publish(topic, message);
}

// 파싱된 leaf expose + 소속 endpoint 라벨
struct ParsedExpose {
    jivi::model::Expose expose;
    std::optional<std::string> endpoint;
};

// z2m expose JSON을 재귀적으로 펼쳐 6개 leaf 타입만 수집한다.
// 컨테이너 타입(switch/light/...)은 features[]를 재귀 탐색하며, endpoint 라벨은 상속된다.
// role은 category(또는 options 출처)로 결정한다.
static void ParseExposesRecursive(const nlohmann::json& exposeJson,
                                  std::vector<ParsedExpose>& out,
                                  bool fromOptions,
                                  const std::optional<std::string>& inheritedEndpoint) {
    if (!exposeJson.is_object()) return;

    std::optional<std::string> endpoint = inheritedEndpoint;
    if (exposeJson.contains("endpoint") && !exposeJson["endpoint"].is_null()) {
        endpoint = exposeJson["endpoint"].get<std::string>();
    }

    std::string typeStr = exposeJson.value("type", std::string{});
    bool isLeaf = (typeStr == "numeric" || typeStr == "binary" || typeStr == "enum" ||
                   typeStr == "composite" || typeStr == "list" || typeStr == "text");
    if (isLeaf) {
        jivi::model::Expose expose = zigbee::expose::ParseExpose(exposeJson);

        std::string category = (exposeJson.contains("category") && exposeJson["category"].is_string())
            ? exposeJson["category"].get<std::string>() : "";
        if (fromOptions || category == "config")      expose.role = "config";
        else if (category == "diagnostic")            expose.role = "diagnostic";
        else                                          expose.role = "primary";

        out.push_back({std::move(expose), endpoint});
        return;
    }

    // 컨테이너 타입: features 재귀 탐색
    if (exposeJson.contains("features") && exposeJson["features"].is_array()) {
        for (const auto& featureJson : exposeJson["features"]) {
            ParseExposesRecursive(featureJson, out, fromOptions, endpoint);
        }
    }
}

void ZigbeeDevice::BuildEndpoints(const nlohmann::json& exposesJson, const nlohmann::json& optionsJson) {
    std::vector<ParsedExpose> parsed;
    if (exposesJson.is_array())
        for (const auto& e : exposesJson)
            ParseExposesRecursive(e, parsed, /*fromOptions=*/false, std::nullopt);
    if (optionsJson.is_array())
        for (const auto& o : optionsJson)
            ParseExposesRecursive(o, parsed, /*fromOptions=*/true, std::nullopt);

    // endpoint 라벨 없음 → device 전역; 있음 → named endpoint(제어점)
    _deviceExposes.clear();
    std::map<std::string, std::map<std::string, jivi::model::Expose>> endpointExposes;
    for (auto& item : parsed) {
        std::string key = item.expose.property.empty() ? item.expose.label : item.expose.property;
        if (key.empty()) continue;
        if (item.endpoint.has_value()) {
            item.expose.endpoint = *item.endpoint;
            endpointExposes[*item.endpoint][key] = std::move(item.expose);
        } else {
            _deviceExposes[key] = std::move(item.expose);
        }
    }

    // 실제 named endpoint만 재생성 (불필요한 것 제거)
    std::set<std::string> desired;
    for (const auto& [epId, _] : endpointExposes) desired.insert(epId);

    for (auto it = _endpointObjects.begin(); it != _endpointObjects.end(); ) {
        if (desired.find(it->first) == desired.end()) it = _endpointObjects.erase(it);
        else ++it;
    }

    for (auto& [epId, exposesMap] : endpointExposes) {
        _endpointObjects[epId] = std::make_unique<DeviceEndpoint>(
            epId,
            _deviceId,
            std::move(exposesMap)
        );
    }
}

const jivi::model::Expose* ZigbeeDevice::findExpose(const std::string& property) const {
    auto match = [&](const std::map<std::string, jivi::model::Expose>& m) -> const jivi::model::Expose* {
        auto it = m.find(property);
        if (it != m.end()) return &it->second;
        for (const auto& [k, e] : m) {
            (void)k;
            if (e.property == property) return &e;
        }
        return nullptr;
    };
    if (const jivi::model::Expose* e = match(_deviceExposes)) return e;
    for (const auto& [epId, ep] : _endpointObjects) {
        (void)epId;
        if (!ep) continue;
        if (const jivi::model::Expose* e = match(ep->GetExposes())) return e;
    }
    return nullptr;
}

core::ResultCode ZigbeeDevice::SetState(const nlohmann::json& stateJson) {
    try {
        if (!stateJson.is_object() || stateJson.empty())
            return core::ResultCode::INVALID_REQUEST;

        int requestCount = 0;
        int successCount = 0;
        zigbee::expose::CheckResultCode lastError = zigbee::expose::CheckResultCode::NONE;
        nlohmann::json mqttPayload = nlohmann::json::object();

        for (auto it = stateJson.begin(); it != stateJson.end(); ++it) {
            ++requestCount;
            const std::string& property = it.key();
            const jivi::model::Expose* expose = findExpose(property);
            if (!expose) {
                lastError = lastError | zigbee::expose::CheckResultCode::INVALID_KEY;
                continue;
            }
            if ((expose->access & zigbee::expose::ACCESS_SET) != zigbee::expose::ACCESS_SET) {
                lastError = lastError | zigbee::expose::CheckResultCode::NO_ACCESS_SET;
                continue;
            }
            auto [rc, prepared] = zigbee::expose::validateSetValue(
                expose->type, property, expose->attributes, it.value());
            if (rc == zigbee::expose::CheckResultCode::OK) {
                for (auto pit = prepared.begin(); pit != prepared.end(); ++pit)
                    mqttPayload[pit.key()] = pit.value();
                ++successCount;
            } else {
                lastError = lastError | rc;
            }
        }

        if (successCount > 0) {
            std::string topic = "zigbee2mqtt/" + _deviceId + "/set";
            auto future = _mqttAdapter.publishWithSetResponse(topic, mqttPayload);
            (void)future.get();
            return successCount == requestCount
                ? core::ResultCode::SUCCESS
                : core::ResultCode::SUCCESS_WITH_PARTIAL_FAILURE;
        }

        if ((lastError & zigbee::expose::CheckResultCode::INVALID_KEY) == zigbee::expose::CheckResultCode::INVALID_KEY)
            return core::ResultCode::INVALID_KEY;
        if ((lastError & zigbee::expose::CheckResultCode::INVALID_VALUE) == zigbee::expose::CheckResultCode::INVALID_VALUE)
            return core::ResultCode::INVALID_VALUE;
        if ((lastError & zigbee::expose::CheckResultCode::NO_ACCESS_SET) == zigbee::expose::CheckResultCode::NO_ACCESS_SET)
            return core::ResultCode::NO_ACCESS;
        return core::ResultCode::INVALID_REQUEST;

    } catch (const std::exception& e) {
        WARN("SetState failed: %s", e.what());
        return core::ResultCode::INVALID_REQUEST;
    }
}

core::ResultCode ZigbeeDevice::SetEndpointName(const std::string& endpointId, const std::string& name) {
    auto it = _endpointObjects.find(endpointId);
    if (it == _endpointObjects.end() || !it->second) return core::ENTITY_NOT_FOUND;
    return it->second->SetEndpointName(name);
}

core::ResultCode ZigbeeDevice::SetEndpointLocation(const std::string& endpointId, uint64_t locationId) {
    auto it = _endpointObjects.find(endpointId);
    if (it == _endpointObjects.end() || !it->second) return core::ENTITY_NOT_FOUND;
    return it->second->SetEndpointLocation(locationId);
}

void ZigbeeDevice::persistSnapshot() const {
    devicedb::DeviceSnapshot s;
    s.deviceId          = _deviceId;
    s.protocolType      = _protocolType;
    s.type              = zigbeeTypeToPersistString(_type);
    s.model             = _model;
    s.vendor            = _vendor;
    s.powerSource       = _powerSource.value_or("");
    s.description       = _description;
    s.supportsOta       = _supportsOta;
    s.registrationState = GetRegistrationState();

    auto pushExpose = [&](const jivi::model::Expose& e, const std::string& epId) {
        devicedb::ExposeRow r;
        r.endpointId     = epId;
        r.property       = e.property;
        r.exposeType     = e.type;
        r.label          = e.label;
        r.description    = e.description;
        r.role           = e.role;
        r.access         = e.access;
        r.attributesJson = e.attributes.dump();
        s.exposes.push_back(std::move(r));
    };

    for (const auto& [key, e] : _deviceExposes) {
        (void)key;
        pushExpose(e, "");
    }
    for (const auto& [epId, ep] : _endpointObjects) {
        if (!ep) continue;
        s.endpointIds.push_back(epId);
        for (const auto& [key, e] : ep->GetExposes()) {
            (void)key;
            pushExpose(e, epId);
        }
    }

    DeviceDAO::GetInstance().UpsertDeviceSnapshot(s);
}
