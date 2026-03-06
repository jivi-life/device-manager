#include "controller/device/ZigbeeDevice.h"

#include <future>
#include <set>
#include <sstream>

#include "controller/device/expose/ZigbeeExposeBinary.h"
#include "controller/device/expose/ZigbeeExposeComposite.h"
#include "controller/device/expose/ZigbeeExposeEnum.h"
#include "controller/device/expose/ZigbeeExposeList.h"
#include "controller/device/expose/ZigbeeExposeNumeric.h"
#include "controller/device/expose/ZigbeeExposeText.h"
#include "controller/database/DeviceDAO.h"

ZigbeeDevice::ZigbeeDevice(const Json::Value& z2mDeviceJsonData, sdbus::IConnection& connection)
    : DeviceBase(connection, z2mDeviceJsonData["ieee_address"].asString())
    , _connection(&connection) {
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
}

ZigbeeDevice::~ZigbeeDevice() {

}

void ZigbeeDevice::updateProperties(const Json::Value& z2mDeviceJsonData) {
    std::string typeStr = z2mDeviceJsonData["type"].asString();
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


    _disabled = jsonHasValue(z2mDeviceJsonData, "disabled") ? z2mDeviceJsonData["disabled"].asBool() : true;
    _isSupported = jsonHasValue(z2mDeviceJsonData, "supported") ? z2mDeviceJsonData["supported"].asBool() : false;
    _friendlyName = z2mDeviceJsonData["friendly_name"].asString();
    _ieeeAddr = z2mDeviceJsonData["ieee_address"].asString();
    _deviceId = _ieeeAddr;
    _networkAddress = static_cast<uint16_t>(z2mDeviceJsonData["network_address"].asInt());
    _interviewCompleted = jsonHasValue(z2mDeviceJsonData, "interview_completed") ? z2mDeviceJsonData["interview_completed"].asBool() : false;
    _interviewing = jsonHasValue(z2mDeviceJsonData, "interviewing") ? z2mDeviceJsonData["interviewing"].asBool() : false;

    if(_type != zigbee::device::Type::UNKNOWN || _interviewCompleted){ // unknown인 경우, interview 중인 경우에 아래 데이터는 할당하지 않음.
        Json::Value definition = jsonHasValue(z2mDeviceJsonData, "definition") ? z2mDeviceJsonData["definition"] : Json::Value();

        Json::Value exposesJson = jsonHasValue(definition, "exposes") ? definition["exposes"] : Json::Value(Json::arrayValue);
        Json::Value optionsJson = jsonHasValue(definition, "options") ? definition["options"] : Json::Value(Json::arrayValue);
        BuildEndpoints(exposesJson, optionsJson);
        
        // Definition의 나머지 필드들을 직접 변수로 저장
        _description = jsonHasValue(definition, "description") ? definition["description"].asString() : "";
        _model = jsonHasValue(definition, "model") ? definition["model"].asString() : "";
        _vendor = jsonHasValue(definition, "vendor") ? definition["vendor"].asString() : "";
        _supportsOta = jsonHasValue(definition, "supports_ota") ? definition["supports_ota"].asBool() : false;

        _dateCode = jsonHasValue(z2mDeviceJsonData, "date_code") ? std::make_optional(z2mDeviceJsonData["date_code"].asString()) : std::nullopt;
        _modelId = jsonHasValue(z2mDeviceJsonData, "model_id") ? std::make_optional(z2mDeviceJsonData["model_id"].asString()) : std::nullopt;
        _manufacturerName = jsonHasValue(z2mDeviceJsonData, "manufacturer") ? std::make_optional(z2mDeviceJsonData["manufacturer"].asString()) : std::nullopt;
        _powerSource = jsonHasValue(z2mDeviceJsonData, "power_source") ? std::make_optional(z2mDeviceJsonData["power_source"].asString()) : std::nullopt;
        
        if(_type != zigbee::device::Type::COORDINATOR && _type != zigbee::device::Type::GROUP) {
            requestGetAllState();
        }
    }
}

void ZigbeeDevice::update(const Json::Value& z2mDeviceJsonData) {
    // 네트워크 주소 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "network_address")) {
        setNetworkAddress(static_cast<uint16_t>(z2mDeviceJsonData["network_address"].asInt()));
    }
    // 비활성화 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "disabled")) {
        setDisabled(z2mDeviceJsonData["disabled"].asBool());
    }

    bool previousInterviewCompleted = _interviewCompleted;
    bool previousInterviewing = _interviewing;
    // 인터뷰 완료 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "interview_completed")) {
        setInterviewCompleted(z2mDeviceJsonData["interview_completed"].asBool());
    }
    // 인터뷰 진행 중 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "interviewing")) {
        setInterviewing(z2mDeviceJsonData["interviewing"].asBool());
    }

    // interview가 완료 된 경우
    if((previousInterviewCompleted != _interviewCompleted && _interviewCompleted)
    || (previousInterviewing != _interviewing && !_interviewing)) {
        updateProperties(z2mDeviceJsonData);
    }
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

dm_client::DeviceInfo ZigbeeDevice::GetDeviceInfoStruct() const {
    dm_client::DeviceInfo info;
    info.protocolType = _protocolType;
    info.deviceId = _deviceId;
    info.name = _deviceName;

    switch (_type) {
        case zigbee::device::Type::COORDINATOR: info.type = "Coordinator"; break;
        case zigbee::device::Type::ROUTER:      info.type = "Router";      break;
        case zigbee::device::Type::ENDDEVICE:   info.type = "EndDevice";   break;
        case zigbee::device::Type::GREENPOWER:  info.type = "GreenPower";  break;
        default:                                info.type = "Unknown";     break;
    }

    info.description = _description;
    info.model = _model;
    info.vendor = _vendor;
    info.powerSource = _powerSource.value_or("");
    info.interviewCompleted = _interviewCompleted;
    info.interviewing = _interviewing;
    info.supportsOta = _supportsOta;
    info.online = _online;

    for (const auto& [endpointId, _] : _endpointObjects) {
        info.endpointIds.push_back(endpointId);
    }

    info.locationId = _locationId;

    return info;
}

std::map<std::string, std::string> ZigbeeDevice::GetEndpointIdPathMap() const {
    std::map<std::string, std::string> endpointIdPathMap;
    for (const auto& [endpointId, endpointObj] : _endpointObjects) {
        if (!endpointObj) continue;
        endpointIdPathMap[endpointId] = endpointObj->GetDbusObjectPath();
    }
    return endpointIdPathMap;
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

void ZigbeeDevice::setInterviewCompleted(bool interviewCompleted) {
    if(_interviewCompleted != interviewCompleted) {
        _interviewCompleted = interviewCompleted;
        LOG("Interview Completed Updated: %d", _interviewCompleted);
    }
}

void ZigbeeDevice::setInterviewing(bool interviewing) {
    if(_interviewing != interviewing) {
        _interviewing = interviewing;
        LOG("Interviewing Updated: %d", _interviewing);
    }
}

void ZigbeeDevice::updateState(const std::string& stateJsonString) {
    Json::Value receivedState;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(stateJsonString);
    if (!Json::parseFromStream(builder, stream, &receivedState, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    // _state를 업데이트하기 전에 oldState를 저장
    Json::Value oldState = _state;
    
    // receivedState와 _state를 비교하여 변경된 값 확인
    Json::Value updatedStates;
    std::vector<std::string> keys = receivedState.getMemberNames();
    for(const auto& key : keys) {
        const Json::Value& value = receivedState[key];
        // _state에 해당 key가 없거나 값이 다른 경우
        if(!_state.isMember(key) || _state[key] != value) {
            updatedStates[key] = value;
            _state[key] = value;
        }
    }

    _linkQuality = jsonHasValue(_state, "linkquality") ? static_cast<uint8_t>(_state["linkquality"].asInt()) : 0;
    _lastSeen = static_cast<uint32_t>(std::time(nullptr));

    // 각 Endpoint에 state 업데이트 전달 (endpoint가 자신과 관련된 property만 필터링)
    // oldState를 전달하여 변경 감지가 올바르게 동작하도록 함
    for (const auto& [_, endpointObj] : _endpointObjects) {
        if (endpointObj) {
            endpointObj->UpdateState(receivedState, oldState);
        }
    }
}

bool ZigbeeDevice::jsonHasValue(const Json::Value& json, const std::string& key) {
    return json.isMember(key) && !json[key].isNull();
}

void ZigbeeDevice::requestGetAllState() {
    // 디바이스의 모든 상태 정보 요청
    std::string topic = "zigbee2mqtt/" + _friendlyName + "/get";
    std::string message = "{\"state\":\"\"}";
    _mqttAdapter.publish(topic, message);
}

std::string ZigbeeDevice::GetEndpointDbusPath(const std::string& endpointId) const {
    return std::string(DEVICE_DBUS_PATH_PREFIX) + _deviceId + "/" + endpointId;
}

// expose JSON 파싱 시 각 expose와 함께 저장할 메타데이터
struct ParsedExposeItem {
    std::shared_ptr<ZigbeeExpose> expose;
    std::optional<std::string> endpoint;
    bool isConfigCategory = false;
};

// 기본 타입의 expose를 JSON에서 생성
std::shared_ptr<ZigbeeExpose> CreateExposeFromJson(const Json::Value& json) {
    return ZigbeeExpose::fromJson(json);
}

// expose JSON을 재귀적으로 파싱하여 파싱 가능한 expose들을 수집
// (expose 구조는 트리 형태일 수 있으며, features 안에 features가 중첩될 수 있음)
void ParseExposesRecursive(const Json::Value& exposeJson,
                           std::vector<ParsedExposeItem>& out,
                           const std::optional<std::string>& inheritedEndpoint = std::nullopt) {
    if (!exposeJson.isObject()) return;

    std::optional<std::string> endpoint = inheritedEndpoint;
    if (exposeJson.isMember("endpoint") && !exposeJson["endpoint"].isNull()) {
        endpoint = exposeJson["endpoint"].asString();
    }

    std::string typeStr = exposeJson.isMember("type") ? exposeJson["type"].asString() : "";
    // 파싱 가능한 기본 타입인지 확인
    bool isParsableType = (typeStr == "numeric" || typeStr == "binary" || typeStr == "enum" ||
                          typeStr == "composite" || typeStr == "list" || typeStr == "text");
    if (isParsableType) {
        auto expose = CreateExposeFromJson(exposeJson);
        if (expose) {
            bool isConfig = exposeJson.isMember("category") && exposeJson["category"].isString() &&
                            exposeJson["category"].asString() == "config";
            out.push_back({expose, endpoint, isConfig});
        }
        return;
    }

    // 파싱 불가능한 타입(예: "switch")의 경우 features 배열을 재귀적으로 탐색
    if (exposeJson.isMember("features") && exposeJson["features"].isArray()) {
        for (const auto& featureJson : exposeJson["features"]) {
            ParseExposesRecursive(featureJson, out, endpoint);
        }
    }
}

void ZigbeeDevice::BuildEndpoints(const Json::Value& exposesJson, const Json::Value& optionsJson) {
    static constexpr const char* ENDPOINT_ID_GLOBAL = "_global";
    static constexpr const char* ENDPOINT_ID_CONFIG = "_config";

    // endpointId -> (key -> expose) 맵으로 수집
    std::map<std::string, std::map<std::string, std::shared_ptr<ZigbeeExpose>>> endpointExposes;
    std::map<std::string, std::map<std::string, std::shared_ptr<ZigbeeExpose>>> endpointOptions;

    // exposes: endpoint 기반 + endpoint 없는 것은 _global, category=config는 _config
    if (exposesJson.isArray()) {
        for (const auto& exposeJson : exposesJson) {
            std::vector<ParsedExposeItem> parsedItems;
            ParseExposesRecursive(exposeJson, parsedItems, std::nullopt);
            for (const auto& item : parsedItems) {
                if (!item.expose) continue;
                
                std::string endpointId = item.endpoint.value_or(std::string(ENDPOINT_ID_GLOBAL));
                if (item.isConfigCategory) endpointId = ENDPOINT_ID_CONFIG;
                
                std::string key = item.expose->getProperty();
                if (key.empty()) key = item.expose->getLabel();
                if (!key.empty()) {
                    endpointExposes[endpointId][key] = item.expose;
                }
            }
        }
    }

    // options: 모두 _config
    if (optionsJson.isArray()) {
        for (const auto& optionJson : optionsJson) {
            std::vector<ParsedExposeItem> parsedItems;
            ParseExposesRecursive(optionJson, parsedItems, std::nullopt);
            for (const auto& item : parsedItems) {
                if (!item.expose) continue;
                
                std::string key = item.expose->getProperty();
                if (key.empty()) key = item.expose->getLabel();
                if (!key.empty()) {
                    endpointOptions[ENDPOINT_ID_CONFIG][key] = item.expose;
                }
            }
        }
    }

    // 필요한 endpoint ID 수집
    std::set<std::string> desired;
    for (const auto& pair : endpointExposes) {
        desired.insert(pair.first);
    }
    for (const auto& pair : endpointOptions) {
        desired.insert(pair.first);
    }
    if (endpointExposes.find(ENDPOINT_ID_GLOBAL) != endpointExposes.end()) desired.insert(ENDPOINT_ID_GLOBAL);
    if (!endpointOptions.empty()) desired.insert(ENDPOINT_ID_CONFIG);

    // 기존 endpoint 중 불필요한 것 제거
    for (auto it = _endpointObjects.begin(); it != _endpointObjects.end(); ) {
        if (desired.find(it->first) == desired.end()) {
            it = _endpointObjects.erase(it);
        } else {
            ++it;
        }
    }

    // 새 endpoint 생성 또는 기존 것 업데이트 (모두 재생성)
    for (const auto& endpointId : desired) {
        std::string path = GetEndpointDbusPath(endpointId);
        
        // endpoint별 exposes와 options를 합쳐서 하나의 맵으로 구성
        std::map<std::string, std::shared_ptr<ZigbeeExpose>> allExposes;
        
        auto itExpose = endpointExposes.find(endpointId);
        if (itExpose != endpointExposes.end()) {
            allExposes.insert(itExpose->second.begin(), itExpose->second.end());
        }
        auto itOpt = endpointOptions.find(endpointId);
        if (itOpt != endpointOptions.end()) {
            allExposes.insert(itOpt->second.begin(), itOpt->second.end());
        }

        // 기존 endpoint를 먼저 파괴하여 DBus unregister → register 순서를 보장
        auto existingIt = _endpointObjects.find(endpointId);
        if (existingIt != _endpointObjects.end()) {
            existingIt->second.reset();
        }

        _endpointObjects[endpointId] = std::make_unique<DeviceEndpoint>(
            *_connection,
            path,
            endpointId,
            _deviceId,
            std::move(allExposes),
            [this]() { return this->GetFullStateJson(); }
        );
    }
}

Json::Value ZigbeeDevice::GetFullStateJson() const {
    Json::Value json;
    json["state"] = _state;
    json["lastSeen"] = static_cast<Json::UInt64>(_lastSeen);
    json["linkQuality"] = static_cast<Json::UInt>(_linkQuality);
    return json;
}
