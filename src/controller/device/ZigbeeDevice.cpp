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

    _friendlyName = deviceJson["friendly_name"].get<std::string>();
    _ieeeAddr = deviceJson["ieee_address"].get<std::string>();
    _networkAddress = static_cast<uint16_t>(deviceJson["network_address"].get<int>());
    _isSupported = jsonHasValue(deviceJson, "supported") ? deviceJson["supported"].get<bool>() : false;
    _disabled = jsonHasValue(deviceJson, "disabled") ? deviceJson["disabled"].get<bool>() : true;
    _interviewCompleted = jsonHasValue(deviceJson, "interview_completed") ? deviceJson["interview_completed"].get<bool>() : false;
    _interviewing = jsonHasValue(deviceJson, "interviewing") ? deviceJson["interviewing"].get<bool>() : false;
    _definition = jsonHasValue(deviceJson, "definition") ? deviceJson["definition"] : json();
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

std::string ZigbeeDevice::getFriendlyName() {
    return _friendlyName;
}

zigbee::device::Type ZigbeeDevice::getType() {
    return _type;
}

void ZigbeeDevice::setNetworkAddress(uint16_t networkAddress) {
    if(_networkAddress != networkAddress) {
        _networkAddress = networkAddress;
        LOG("Network Address Updated: %d", _networkAddress);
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

std::string ZigbeeDevice::toString() {
    std::stringstream ss;
    ss << "ZigbeeDevice {"
       << "\n  type: " << static_cast<int>(_type)
       << "\n  friendlyName: " << _friendlyName
       << "\n  ieeeAddr: " << _ieeeAddr 
       << "\n  networkAddress: " << _networkAddress
       << "\n  isSupported: " << (_isSupported ? "true" : "false")
       << "\n  disabled: " << (_disabled ? "true" : "false")
       << "\n  definition: " << _definition.dump()
       << "\n  endpoints: " << _endpoints.dump()
       << "\n  interviewCompleted: " << (_interviewCompleted ? "true" : "false")
       << "\n  interviewing: " << (_interviewing ? "true" : "false")
       << "\n  dateCode: " << (_dateCode.has_value() ? *_dateCode : "null")
       << "\n  modelId: " << (_modelId.has_value() ? *_modelId : "null")
       << "\n  manufacturerName: " << (_manufacturerName.has_value() ? *_manufacturerName : "null")
       << "\n  powerSource: " << (_powerSource.has_value() ? *_powerSource : "null")
       << "\n  description: " << _description
       << "\n  model: " << _model
       << "\n  vendor: " << _vendor
       << "\n  supportsOta: " << (_supportsOta ? "true" : "false")
       << "\n}";
    return ss.str();
}

device::RequestSetResult ZigbeeDevice::requestSet(const std::string& requestJson) {
    try{
        json request = json::parse(requestJson);
        bool isKeyValid = true;
        bool isValueValid = true;
        for(const auto& [key, value] : request.items()) {
            LOG("Request - Key: %s, Value: %s", key.c_str(), value.dump().c_str());
            // TODO: 요청한 Set key,value 값이 유효한 값인지 확인하는 로직 추가.
            // _state json에서 key가 존재하는지 확인
            if(!_state.contains(key)) {
                isKeyValid = false;
                WARN("Invalid key: %s", key.c_str());
                break;
            }
        }

        if(isKeyValid && isValueValid) {
            std::string topic = "zigbee2mqtt/" + _friendlyName + "/set";
            _mqttAdapter.publish(topic, requestJson);
        }else {
            return isKeyValid ? device::RequestSetResult::INVALID_VALUE : device::RequestSetResult::INVALID_KEY;
        }
    }catch(const std::exception& e) {
        WARN("Invalid request: %s", e.what());
        return device::RequestSetResult::INVALID_REQUEST;
    }
    return device::RequestSetResult::SUCCESS;
}

void ZigbeeDevice::setState(const std::string& stateJsonString) {
    _state = json::parse(stateJsonString);
    _linkQuality = jsonHasValue(_state, "linkquality") ? _state["linkquality"].get<uint8_t>() : 0;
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