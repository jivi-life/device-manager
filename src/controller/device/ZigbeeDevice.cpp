#include "controller/device/ZigbeeDevice.h"

ZigbeeDevice::ZigbeeDevice(json z2mDeviceJsonData) {
    _protocolType = "Zigbee";
    updateProperties(z2mDeviceJsonData);
}

ZigbeeDevice::~ZigbeeDevice() {

}

void ZigbeeDevice::updateProperties(const json& z2mDeviceJsonData) {
    std::string typeStr = z2mDeviceJsonData["type"].get<std::string>();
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
    _friendlyName = z2mDeviceJsonData["friendly_name"].get<std::string>();
    _deviceId = _friendlyName;
    _ieeeAddr = z2mDeviceJsonData["ieee_address"].get<std::string>();
    _networkAddress = static_cast<uint16_t>(z2mDeviceJsonData["network_address"].get<int>());
    _interviewCompleted = jsonHasValue(z2mDeviceJsonData, "interview_completed") ? z2mDeviceJsonData["interview_completed"].get<bool>() : false;
    _interviewing = jsonHasValue(z2mDeviceJsonData, "interviewing") ? z2mDeviceJsonData["interviewing"].get<bool>() : false;

    if(_type != zigbee::device::Type::UNKNOWN || _interviewCompleted){ // unknown인 경우, interview 중인 경우에 아래 데이터는 할당하지 않음.
        _definition = jsonHasValue(z2mDeviceJsonData, "definition") ? z2mDeviceJsonData["definition"] : json();
        if(jsonHasValue(_definition, "exposes")) _exposesHandler.setExposes(_definition["exposes"]);
        _endpoints = jsonHasValue(z2mDeviceJsonData, "endpoints") ? z2mDeviceJsonData["endpoints"] : json();
        _dateCode = jsonHasValue(z2mDeviceJsonData, "date_code") ? std::make_optional(z2mDeviceJsonData["date_code"].get<std::string>()) : std::nullopt;
        _modelId = jsonHasValue(z2mDeviceJsonData, "model_id") ? std::make_optional(z2mDeviceJsonData["model_id"].get<std::string>()) : std::nullopt;
        _manufacturerName = jsonHasValue(z2mDeviceJsonData, "manufacturer") ? std::make_optional(z2mDeviceJsonData["manufacturer"].get<std::string>()) : std::nullopt;
        _powerSource = jsonHasValue(z2mDeviceJsonData, "power_source") ? std::make_optional(z2mDeviceJsonData["power_source"].get<std::string>()) : std::nullopt;

        extractDefinitionData();
        if(_type != zigbee::device::Type::COORDINATOR && _type != zigbee::device::Type::GROUP) {
            requestGetAllState();
        }
    }
}

void ZigbeeDevice::update(const json& z2mDeviceJsonData) {
    // 네트워크 주소 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "network_address")) {
        setNetworkAddress(static_cast<uint16_t>(z2mDeviceJsonData["network_address"].get<int>()));
    }
    // 비활성화 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "disabled")) {
        setDisabled(z2mDeviceJsonData["disabled"].get<bool>());
    }

    bool previousInterviewCompleted = _interviewCompleted;
    bool previousInterviewing = _interviewing;
    // 인터뷰 완료 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "interview_completed")) {
        setInterviewCompleted(z2mDeviceJsonData["interview_completed"].get<bool>());
    }
    // 인터뷰 진행 중 상태 업데이트
    if (jsonHasValue(z2mDeviceJsonData, "interviewing")) {
        setInterviewing(z2mDeviceJsonData["interviewing"].get<bool>());
    }

    // interview가 완료 된 경우
    if((previousInterviewCompleted != _interviewCompleted && _interviewCompleted)
    || (previousInterviewing != _interviewing && !_interviewing)) {
        updateProperties(z2mDeviceJsonData);
        _dbusSender.EmitDeviceInfoUpdated(GetDeviceInfoJson().dump());
    }
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

json ZigbeeDevice::GetDeviceInfoJson() const {
    json deviceInfoJson;
    deviceInfoJson["protocolType"] = _protocolType;
    deviceInfoJson["deviceId"] = _deviceId;
    deviceInfoJson["type"] = _type==zigbee::device::Type::COORDINATOR ? "Coordinator" : _type==zigbee::device::Type::ROUTER ? "Router" : _type==zigbee::device::Type::ENDDEVICE ? "EndDevice" : _type==zigbee::device::Type::GREENPOWER ? "GreenPower" : "Unknown";
    deviceInfoJson["interviewCompleted"] = _interviewCompleted;
    deviceInfoJson["interviewing"] = _interviewing;
    if(!_definition.empty()) {
        deviceInfoJson["definition"] = _definition;
    }
    if(_powerSource.has_value()) {
        deviceInfoJson["powerSource"] = _powerSource.value();
    }
    return deviceInfoJson;
}

Json::Value ZigbeeDevice::GetDeviceStateJson() const {
    Json::Value deviceStateJson;
    deviceStateJson["deviceId"] = _deviceId;    
    // nlohmann::json _state를 jsoncpp Json::Value로 변환
    Json::Reader reader;
    Json::Value stateValue;
    reader.parse(_state.dump(), stateValue);
    deviceStateJson["deviceState"] = stateValue;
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
        json request = json::parse(requestJson);
        int requestCount = request.size();
        zigbee::expose::CheckResultCode checkKVResult = zigbee::expose::CheckResultCode::NONE;
        for(const auto& [key, value] : request.items()) {
            TEST("Request - Key: %s, Value: %s", key.c_str(), value.dump().c_str());
            // 요청한 Set key,value 값이 유효한 값인지 확인
            zigbee::expose::CheckResultCode checkKV = _exposesHandler.checkExposeKeyValue(key, value);
            if(checkKV == zigbee::expose::CheckResultCode::OK){
                requestCount--;
            }
            checkKVResult = checkKVResult | checkKV;
        }

        if(requestCount < request.size()) { // 유효한 요청이 1개 이상 있는 경우 (= checkKVResult 값에 OK가 있는 경우)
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
    json receivedState = json::parse(stateJsonString);
    json updatedStates;
    // receivedState와 _state를 비교하여 변경된 값 확인
    for(const auto& [key, value] : receivedState.items()) {
        // _state에 해당 key가 없거나 값이 다른 경우
        if(!_state.contains(key) || _state[key] != value) {
            updatedStates[key] = value;
            _state[key] = value;
        }
    }

    // 변경된 상태가 있으면 DBus 시그널 발생
    if(!updatedStates.empty()) {
        DBusSignalEmitter::GetInstance().EmitDeviceStateChanged(_friendlyName, updatedStates.dump());
    }
    _linkQuality = jsonHasValue(_state, "linkquality") ? _state["linkquality"].get<uint8_t>() : 0;
    _lastSeen = static_cast<uint32_t>(std::time(nullptr));
}

void ZigbeeDevice::extractDefinitionData() {
    _description = jsonHasValue(_definition, "description") ? _definition["description"].get<std::string>() : "";
    _model = jsonHasValue(_definition, "model") ? _definition["model"].get<std::string>() : "";
    _vendor = jsonHasValue(_definition, "vendor") ? _definition["vendor"].get<std::string>() : "";
    _supportsOta = jsonHasValue(_definition, "supports_ota") ? _definition["supports_ota"].get<bool>() : false;

    // TODO : 디바이스 정의 데이터(definition)를 단순화하여 _extractDeviceData에 저장
    
}

bool ZigbeeDevice::jsonHasValue(const json& json, const std::string& key) {
    return json.contains(key) && !json[key].is_null();
}

void ZigbeeDevice::requestGetAllState() {
    // 디바이스의 모든 상태 정보 요청
    std::string topic = "zigbee2mqtt/" + _friendlyName + "/get";
    std::string message = "{\"state\":\"\"}";
    _mqttAdapter.publish(topic, message);
}