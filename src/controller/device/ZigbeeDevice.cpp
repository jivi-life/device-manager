#include "controller/device/ZigbeeDevice.h"
#include "controller/device/ZigbeeChildDevice.h"

ZigbeeDevice::ZigbeeDevice(const Json::Value& z2mDeviceJsonData, GDBusConnection* connection)
    : Device(connection, z2mDeviceJsonData["friendly_name"].asString()) {
    _protocolType = "Zigbee";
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
    _deviceId = _friendlyName;
    _ieeeAddr = z2mDeviceJsonData["ieee_address"].asString();
    _networkAddress = static_cast<uint16_t>(z2mDeviceJsonData["network_address"].asInt());
    _interviewCompleted = jsonHasValue(z2mDeviceJsonData, "interview_completed") ? z2mDeviceJsonData["interview_completed"].asBool() : false;
    _interviewing = jsonHasValue(z2mDeviceJsonData, "interviewing") ? z2mDeviceJsonData["interviewing"].asBool() : false;

    if(_type != zigbee::device::Type::UNKNOWN || _interviewCompleted){ // unknown인 경우, interview 중인 경우에 아래 데이터는 할당하지 않음.
        Json::Value definition = jsonHasValue(z2mDeviceJsonData, "definition") ? z2mDeviceJsonData["definition"] : Json::Value();
        
        // 기존 child device 초기화
        _childDeviceMap.clear();
        
        // Exposes 파싱
        _exposes.clear();
        if(jsonHasValue(definition, "exposes")) {
            processExposes(definition["exposes"], false);
        }
        
        // Options 파싱 (별도로 관리)
        _options.clear();
        if(jsonHasValue(definition, "options")) {
            processExposes(definition["options"], true);
        }
        
        // Definition의 나머지 필드들을 직접 변수로 저장
        _description = jsonHasValue(definition, "description") ? definition["description"].asString() : "";
        _model = jsonHasValue(definition, "model") ? definition["model"].asString() : "";
        _vendor = jsonHasValue(definition, "vendor") ? definition["vendor"].asString() : "";
        _supportsOta = jsonHasValue(definition, "supports_ota") ? definition["supports_ota"].asBool() : false;
        
        _endpoints = jsonHasValue(z2mDeviceJsonData, "endpoints") ? z2mDeviceJsonData["endpoints"] : Json::Value();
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
        Json::StreamWriterBuilder writer;
        writer["indentation"] = "";
        EmitInfoUpdated(Json::writeString(writer, GetDeviceInfoJson()));
    }
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

Json::Value ZigbeeDevice::GetDeviceInfoJson() const {
    Json::Value deviceInfoJson;
    deviceInfoJson["protocolType"] = _protocolType;
    deviceInfoJson["deviceId"] = _deviceId;
    deviceInfoJson["type"] = _type==zigbee::device::Type::COORDINATOR ? "Coordinator" : _type==zigbee::device::Type::ROUTER ? "Router" : _type==zigbee::device::Type::ENDDEVICE ? "EndDevice" : _type==zigbee::device::Type::GREENPOWER ? "GreenPower" : "Unknown";
    deviceInfoJson["interviewCompleted"] = _interviewCompleted;
    deviceInfoJson["interviewing"] = _interviewing;
    
    // Definition 필드들을 최상위 레벨로 직접 추가
    if(!_description.empty()) {
        deviceInfoJson["description"] = _description;
    }
    if(!_model.empty()) {
        deviceInfoJson["model"] = _model;
    }
    if(!_vendor.empty()) {
        deviceInfoJson["vendor"] = _vendor;
    }
    deviceInfoJson["supports_ota"] = _supportsOta;
    if(_powerSource.has_value()) {
        deviceInfoJson["powerSource"] = _powerSource.value();
    }
    
    // Exposes 추가
    if(!_exposes.empty()) {
        Json::Value exposesArray(Json::arrayValue);
        for(const auto& expose : _exposes) {
            if(expose) {
                exposesArray.append(expose->toJson());
            }
        }
        deviceInfoJson["exposes"] = exposesArray;
    }
    
    // Options 추가
    if(!_options.empty()) {
        Json::Value optionsArray(Json::arrayValue);
        for(const auto& option : _options) {
            if(option) {
                optionsArray.append(option->toJson());
            }
        }
        deviceInfoJson["options"] = optionsArray;
    }
    
    return deviceInfoJson;
}

Json::Value ZigbeeDevice::GetDeviceStateJson() const {
    Json::Value deviceStateJson;
    deviceStateJson["deviceId"] = _deviceId;    
    deviceStateJson["deviceState"] = _state;
    deviceStateJson["lastSeen"] = static_cast<Json::UInt64>(_lastSeen);
    deviceStateJson["linkQuality"] = static_cast<Json::UInt>(_linkQuality);
    return deviceStateJson;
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

dbus::ResultCode ZigbeeDevice::RequestSet(const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    try{
        Json::Value request;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream stream(requestJson);
        if (!Json::parseFromStream(builder, stream, &request, &errors)) {
            WARN("JSON Parse Error: %s", errors.c_str());
            return dbus::ResultCode::INVALID_REQUEST;
        }
        
        int requestCount = request.size();
        zigbee::expose::CheckResultCode checkKVResult = zigbee::expose::CheckResultCode::NONE;
        std::vector<std::string> keys = request.getMemberNames();
        for(const auto& key : keys) {
            const Json::Value& value = request[key];
            TEST("Request - Key: %s, Value: %s", key.c_str(), value.toStyledString().c_str());
            // 요청한 Set key,value 값이 유효한 값인지 확인
            zigbee::expose::CheckResultCode checkKV = zigbee::expose::checkExposeKeyValue(_exposes, key, value);
            if(checkKV == zigbee::expose::CheckResultCode::OK){
                requestCount--;
            }
            checkKVResult = checkKVResult | checkKV;
        }

        if(requestCount < static_cast<int>(request.size())) { // 유효한 요청이 1개 이상 있는 경우 (= checkKVResult 값에 OK가 있는 경우)
            std::string topic = "zigbee2mqtt/" + _friendlyName + "/set";
            std::future<std::string> future = _mqttAdapter.publishWithSetResponse(topic, request);
            std::string response = future.get();
            // TODO : 현재 코드는 Transaction 처리를 Set 요청 이후 target device에서 상태 정보가 오면 Ok 처리하고 있음.
            // 실제 state data(response)를 확인해서 요청한 set이 적용되었는지까지 확인하려면 추가 로직 구현필요.
            result = requestCount == 0 ? dbus::ResultCode::SUCCESS : dbus::ResultCode::SUCCESS_WITH_PARTIAL_FAILURE;
        }else{
            if((checkKVResult & zigbee::expose::CheckResultCode::INVALID_KEY) == zigbee::expose::CheckResultCode::INVALID_KEY) {
                result = dbus::ResultCode::INVALID_KEY;
            }else if((checkKVResult & zigbee::expose::CheckResultCode::INVALID_VALUE) == zigbee::expose::CheckResultCode::INVALID_VALUE) {
                result = dbus::ResultCode::INVALID_VALUE;
            }else if((checkKVResult & zigbee::expose::CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE) == zigbee::expose::CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE) {
                result = dbus::ResultCode::INVALID_REQUEST;
            }else if((checkKVResult & zigbee::expose::CheckResultCode::NO_ACCESS_SET) == zigbee::expose::CheckResultCode::NO_ACCESS_SET) {
                result = dbus::ResultCode::NO_ACCESS;
            }else if((checkKVResult & zigbee::expose::CheckResultCode::CODE_ERROR) == zigbee::expose::CheckResultCode::CODE_ERROR) {
                result = dbus::ResultCode::INVALID_REQUEST;
            }else {
                result = dbus::ResultCode::INVALID_REQUEST;
            }
        }
    }catch(const std::exception& e) {
        WARN("Invalid request: %s", e.what());
        result = dbus::ResultCode::INVALID_REQUEST;
    }
    return result;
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
    
    // Child device가 있으면 state를 분배
    if(!_childDeviceMap.empty()) {
        distributeStateToChildren(receivedState);
    }
    
    Json::Value updatedStates;
    // receivedState와 _state를 비교하여 변경된 값 확인
    std::vector<std::string> keys = receivedState.getMemberNames();
    for(const auto& key : keys) {
        const Json::Value& value = receivedState[key];
        // _state에 해당 key가 없거나 값이 다른 경우
        if(!_state.isMember(key) || _state[key] != value) {
            updatedStates[key] = value;
            _state[key] = value;
        }
    }

    // 변경된 상태가 있으면 DBus 시그널 발생
    if(!updatedStates.empty()) {
        Json::StreamWriterBuilder writer;
        writer["indentation"] = "";
        EmitStateChanged(Json::writeString(writer, updatedStates));
    }
    _linkQuality = jsonHasValue(_state, "linkquality") ? static_cast<uint8_t>(_state["linkquality"].asInt()) : 0;
    _lastSeen = static_cast<uint32_t>(std::time(nullptr));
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


const std::map<std::string, std::shared_ptr<ZigbeeChildDevice>>& ZigbeeDevice::getChildDeviceMap() const {
    return _childDeviceMap;
}

bool ZigbeeDevice::hasChildDevice() {
    return !_childDeviceMap.empty();
}

void ZigbeeDevice::addExpose(std::shared_ptr<ZigbeeExpose> expose) {
    if(expose) {
        _exposes.push_back(expose);
    }
}

void ZigbeeDevice::addOption(std::shared_ptr<ZigbeeExpose> option) {
    if(option) {
        _options.push_back(option);
    }
}

ZigbeeChildDevice* ZigbeeDevice::getOrCreateChildDevice(const std::string& endpoint) {
    // 기존 child device 찾기 (O(1) 검색)
    auto it = _childDeviceMap.find(endpoint);
    if(it != _childDeviceMap.end()) {
        return it->second.get();
    }
    
    // Child device가 없으면 생성
    auto childDevice = std::make_shared<ZigbeeChildDevice>(
        std::shared_ptr<ZigbeeDevice>(this, [](ZigbeeDevice*){}), // Non-owning shared_ptr
        endpoint
    );
    _childDeviceMap[endpoint] = childDevice; // Map에 추가하여 빠른 검색 가능
    
    LOG("Child device created: %s (endpoint: %s)", childDevice->GetDeviceId().c_str(), endpoint.c_str());
    
    return childDevice.get();
}

void ZigbeeDevice::processExposes(const Json::Value& exposesJson, bool isOption) {
    for(const auto& exposeJson : exposesJson) {
        std::shared_ptr<ZigbeeExpose> expose = ZigbeeExpose::fromJson(exposeJson);
        if(!expose) {
            continue;
        }
        
        if(expose->getEndpointName().has_value()) {
            // Endpoint가 있는 expose는 child device에 추가
            std::string endpoint = expose->getEndpointName().value();
            ZigbeeChildDevice* child = getOrCreateChildDevice(endpoint);
            if(isOption) {
                child->addOption(expose);
            } else {
                child->addExpose(expose);
            }
        } else {
            // Endpoint가 없는 expose는 parent device에 추가
            if(isOption) {
                addOption(expose);
            } else {
                addExpose(expose);
            }
        }
    }
}

void ZigbeeDevice::distributeStateToChildren(const Json::Value& receivedState) {
    // State의 각 property를 분석하여 endpoint별로 분배
    std::map<std::string, Json::Value> stateByEndpoint;
    
    std::vector<std::string> keys = receivedState.getMemberNames();
    for(const auto& key : keys) {
        const Json::Value& value = receivedState[key];
        
        // Property 이름에서 endpoint suffix 추출
        // 예: "state_left" -> endpoint="left", property="state"
        // Map을 역순으로 검색하여 긴 endpoint부터 매칭 (예: "left"와 "left_right" 구분)
        bool foundEndpoint = false;
        for(auto it = _childDeviceMap.rbegin(); it != _childDeviceMap.rend(); ++it) {
            const std::string& endpoint = it->first;
            std::string suffix = "_" + endpoint;
            
            if(key.size() > suffix.size() && 
               key.substr(key.size() - suffix.size()) == suffix) {
                // 이 property는 해당 child에게 전달
                if(stateByEndpoint.find(endpoint) == stateByEndpoint.end()) {
                    stateByEndpoint[endpoint] = Json::Value(Json::objectValue);
                }
                stateByEndpoint[endpoint][key] = value;
                foundEndpoint = true;
                break;
            }
        }
        
        // Endpoint가 없는 property는 parent의 것으로 간주 (자동으로 처리됨)
    }
    
    // 각 child에게 해당하는 state 전달
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    for(const auto& [endpoint, state] : stateByEndpoint) {
        auto it = _childDeviceMap.find(endpoint);
        if(it != _childDeviceMap.end()) {
            it->second->updateState(Json::writeString(writer, state));
        }
    }
}
