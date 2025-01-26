#include "controller/device/ZigbeeDevice.h"

ZigbeeDevice::ZigbeeDevice(json deviceJson) {
    std::string typeStr = deviceJson["type"].get<std::string>();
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

    _protocolType = "Zigbee";

    _friendlyName = deviceJson["friendly_name"].get<std::string>();
    _deviceId = _friendlyName;
    _deviceName = _friendlyName;
    _ieeeAddr = deviceJson["ieee_address"].get<std::string>();
    _networkAddress = static_cast<uint16_t>(deviceJson["network_address"].get<int>());
    _isSupported = jsonHasValue(deviceJson, "supported") ? deviceJson["supported"].get<bool>() : false;
    _disabled = jsonHasValue(deviceJson, "disabled") ? deviceJson["disabled"].get<bool>() : true;
    _interviewCompleted = jsonHasValue(deviceJson, "interview_completed") ? deviceJson["interview_completed"].get<bool>() : false;
    _interviewing = jsonHasValue(deviceJson, "interviewing") ? deviceJson["interviewing"].get<bool>() : false;
    _definition = jsonHasValue(deviceJson, "definition") ? deviceJson["definition"] : json();
    if(jsonHasValue(_definition, "exposes")) _exposesHandler.setExposes(_definition["exposes"]);
    _endpoints = jsonHasValue(deviceJson, "endpoints") ? deviceJson["endpoints"] : json();
    _dateCode = jsonHasValue(deviceJson, "date_code") ? std::make_optional(deviceJson["date_code"].get<std::string>()) : std::nullopt;
    _modelId = jsonHasValue(deviceJson, "model_id") ? std::make_optional(deviceJson["model_id"].get<std::string>()) : std::nullopt;
    _manufacturerName = jsonHasValue(deviceJson, "manufacturer") ? std::make_optional(deviceJson["manufacturer"].get<std::string>()) : std::nullopt;
    _powerSource = jsonHasValue(deviceJson, "power_source") ? std::make_optional(deviceJson["power_source"].get<std::string>()) : std::nullopt;

    extractDefinitionData();
    if(_type != zigbee::device::Type::COORDINATOR && _type != zigbee::device::Type::GROUP) {
        requestGetAllState();
    }
}

ZigbeeDevice::~ZigbeeDevice() {

}

void ZigbeeDevice::update(const json& deviceJson) {
    // 네트워크 주소 업데이트
    if (jsonHasValue(deviceJson, "network_address")) {
        setNetworkAddress(static_cast<uint16_t>(deviceJson["network_address"].get<int>()));
    }
    // 비활성화 상태 업데이트
    if (jsonHasValue(deviceJson, "disabled")) {
        setDisabled(deviceJson["disabled"].get<bool>());
    }
    // 인터뷰 완료 상태 업데이트
    if (jsonHasValue(deviceJson, "interview_completed")) {
        setInterviewCompleted(deviceJson["interview_completed"].get<bool>());
    }
    // 인터뷰 진행 중 상태 업데이트
    if (jsonHasValue(deviceJson, "interviewing")) {
        setInterviewing(deviceJson["interviewing"].get<bool>());
    }
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

json ZigbeeDevice::getDeviceInfoJson() const {
    json deviceInfoJson;
    deviceInfoJson["protocolType"] = _protocolType;
    deviceInfoJson["deviceId"] = _deviceId;
    deviceInfoJson["deviceName"] = _deviceName;
    deviceInfoJson["type"] = _type==zigbee::device::Type::COORDINATOR ? "Coordinator" : _type==zigbee::device::Type::ROUTER ? "Router" : _type==zigbee::device::Type::ENDDEVICE ? "EndDevice" : _type==zigbee::device::Type::GREENPOWER ? "GreenPower" : "Unknown";
    deviceInfoJson["definition"] = _definition;
    if(_powerSource.has_value()) {
        deviceInfoJson["powerSource"] = *_powerSource;
    }
    return deviceInfoJson;
}

bool ZigbeeDevice::setDeviceName(const std::string& deviceName) {
    if(_deviceName != deviceName) {
        _deviceName = deviceName;
        _dbusSender.EmitDeviceRenamed(_deviceId, _deviceName);
        LOG("%s - Device Name Updated: %s", _deviceId.c_str(), _deviceName.c_str());
        return true;
    }
    return false;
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

dbus::ResultCode ZigbeeDevice::requestSet(const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    try{
        json request = json::parse(requestJson);
        int setRequestCount = request.size();
        for(const auto& [key, value] : request.items()) {
            LOG("Request - Key: %s, Value: %s", key.c_str(), value.dump().c_str());
            // 요청한 Set key,value 값이 유효한 값인지 확인
            zigbee::expose::CheckResultCode checkKV = _exposesHandler.checkExposeKeyValue(key, value);
            switch(checkKV) {
                case zigbee::expose::CheckResultCode::OK:
                    setRequestCount--;
                    result = dbus::ResultCode::SUCCESS;
                    break;
                case zigbee::expose::CheckResultCode::INVALID_KEY:
                    result = dbus::ResultCode::INVALID_KEY;
                    break;
                case zigbee::expose::CheckResultCode::INVALID_VALUE:
                    result = dbus::ResultCode::INVALID_VALUE;
                    break;
                case zigbee::expose::CheckResultCode::NO_ACCESS_SET:
                    result = dbus::ResultCode::NO_ACCESS_SET;
                    break;
                case zigbee::expose::CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE:
                    result = dbus::ResultCode::INVALID_REQUEST;
                    break;
                case zigbee::expose::CheckResultCode::CODE_ERROR:
                    result = dbus::ResultCode::CODE_ERROR;
                    break;
                default:
                    result = dbus::ResultCode::UNKNOWN_ERROR;
                    break;
            }
        }

        if(setRequestCount < request.size()) {
            std::string topic = "zigbee2mqtt/" + _friendlyName + "/set";
            _mqttAdapter.publish(topic, requestJson);
            result = setRequestCount == 0 ? dbus::ResultCode::SUCCESS : dbus::ResultCode::SUCCESS_WITH_SOME_FAILED;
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
        DBusSender::getInstance().EmitDeviceStateChanged(_friendlyName, updatedStates.dump());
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