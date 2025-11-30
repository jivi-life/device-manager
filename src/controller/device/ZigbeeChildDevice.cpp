#include "controller/device/ZigbeeChildDevice.h"

ZigbeeChildDevice::ZigbeeChildDevice(std::shared_ptr<ZigbeeDevice> parent, 
                                       const std::string& endpointName)
    : ZigbeeDevice(Json::Value()), // 빈 생성자로 초기화
      _parentDevice(parent),
      _endpointName(endpointName) {
    
    // Parent의 정보 복사
    _protocolType = "Zigbee";
    _parentIeeeAddr = parent->GetDeviceId();
    _parentFriendlyName = _parentIeeeAddr; // Parent의 friendlyName은 deviceId와 동일
    
    // Child device의 고유 ID 생성: parent_ieeeAddr/endpoint
    _deviceId = _parentIeeeAddr + "/" + endpointName;
    
    // Parent의 기본 정보 복사
    Json::Value parentInfo = parent->GetDeviceInfoJson();
    _type = parent->getType();
    _interviewCompleted = true; // Child는 parent가 interview 완료된 후 생성됨
    _interviewing = false;
    
    // Parent의 definition 정보를 직접 변수로 복사 (최상위 레벨에서)
    _description = parentInfo.isMember("description") ? parentInfo["description"].asString() : "";
    _model = parentInfo.isMember("model") ? parentInfo["model"].asString() : "";
    _vendor = parentInfo.isMember("vendor") ? parentInfo["vendor"].asString() : "";
    _supportsOta = parentInfo.isMember("supports_ota") ? parentInfo["supports_ota"].asBool() : false;
    
    if(parentInfo.isMember("powerSource")) {
        _powerSource = parentInfo["powerSource"].asString();
    }
    
    LOG("ZigbeeChildDevice created - deviceId: %s, endpoint: %s", _deviceId.c_str(), _endpointName.c_str());
}

ZigbeeChildDevice::~ZigbeeChildDevice() {
    LOG("ZigbeeChildDevice destroyed - deviceId: %s", _deviceId.c_str());
}

dbus::ResultCode ZigbeeChildDevice::RequestSet(const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    try {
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
        
        // Endpoint별 property 이름으로 변환하여 체크
        Json::Value transformedRequest;
        for(const auto& key : keys) {
            const Json::Value& value = request[key];
            // Property 이름에 endpoint suffix를 추가
            // 예: "state" -> "state_left"
            std::string transformedKey = key + "_" + _endpointName;
            
            // 원본 key로도 체크 시도 (이미 suffix가 붙어있을 수 있음)
            zigbee::expose::CheckResultCode checkKV = zigbee::expose::checkExposeKeyValue(_exposes, key, value);
            if(checkKV == zigbee::expose::CheckResultCode::OK){
                requestCount--;
                transformedRequest[transformedKey] = value;
            } else {
                // 변환된 key로 체크
                checkKV = zigbee::expose::checkExposeKeyValue(_exposes, transformedKey, value);
                if(checkKV == zigbee::expose::CheckResultCode::OK){
                    requestCount--;
                    transformedRequest[transformedKey] = value;
                }
            }
            checkKVResult = checkKVResult | checkKV;
        }

        if(requestCount < static_cast<int>(request.size())) {
            // Parent의 friendlyName을 사용하여 MQTT 발행
            std::string topic = "zigbee2mqtt/" + _parentFriendlyName + "/set";
            std::future<std::string> future = _mqttAdapter.publishWithSetResponse(topic, transformedRequest);
            std::string response = future.get();
            result = requestCount == 0 ? dbus::ResultCode::SUCCESS : dbus::ResultCode::SUCCESS_WITH_PARTIAL_FAILURE;
        } else {
            if((checkKVResult & zigbee::expose::CheckResultCode::INVALID_KEY) == zigbee::expose::CheckResultCode::INVALID_KEY) {
                result = dbus::ResultCode::INVALID_KEY;
            } else if((checkKVResult & zigbee::expose::CheckResultCode::INVALID_VALUE) == zigbee::expose::CheckResultCode::INVALID_VALUE) {
                result = dbus::ResultCode::INVALID_VALUE;
            } else if((checkKVResult & zigbee::expose::CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE) == zigbee::expose::CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE) {
                result = dbus::ResultCode::INVALID_REQUEST;
            } else if((checkKVResult & zigbee::expose::CheckResultCode::NO_ACCESS_SET) == zigbee::expose::CheckResultCode::NO_ACCESS_SET) {
                result = dbus::ResultCode::NO_ACCESS;
            } else if((checkKVResult & zigbee::expose::CheckResultCode::CODE_ERROR) == zigbee::expose::CheckResultCode::CODE_ERROR) {
                result = dbus::ResultCode::INVALID_REQUEST;
            } else {
                result = dbus::ResultCode::INVALID_REQUEST;
            }
        }
    } catch(const std::exception& e) {
        WARN("Invalid request: %s", e.what());
        result = dbus::ResultCode::INVALID_REQUEST;
    }
    return result;
}

Json::Value ZigbeeChildDevice::GetDeviceInfoJson() const {
    // 부모 클래스의 구현을 재사용
    Json::Value deviceInfoJson = ZigbeeDevice::GetDeviceInfoJson();
    
    // Child device에만 필요한 필드 추가
    deviceInfoJson["parentDeviceId"] = _parentIeeeAddr;
    
    return deviceInfoJson;
}

void ZigbeeChildDevice::updateState(const std::string& stateJsonString) {
    Json::Value receivedState;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(stateJsonString);
    if (!Json::parseFromStream(builder, stream, &receivedState, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    Json::Value updatedStates;
    // receivedState에서 이 endpoint에 해당하는 property만 처리
    std::vector<std::string> keys = receivedState.getMemberNames();
    for(const auto& key : keys) {
        const Json::Value& value = receivedState[key];
        
        // Endpoint suffix를 제거한 property 이름 생성
        // 예: "state_left" -> "state"
        std::string suffix = "_" + _endpointName;
        std::string cleanKey = key;
        if(key.size() > suffix.size() && 
           key.substr(key.size() - suffix.size()) == suffix) {
            cleanKey = key.substr(0, key.size() - suffix.size());
        }
        
        // _state에 해당 key가 없거나 값이 다른 경우
        if(!_state.isMember(cleanKey) || _state[cleanKey] != value) {
            updatedStates[cleanKey] = value;
            _state[cleanKey] = value;
        }
    }

    // 변경된 상태가 있으면 DBus 시그널 발생
    if(!updatedStates.empty()) {
        Json::StreamWriterBuilder writer;
        writer["indentation"] = "";
        DBusSignalEmitter::GetInstance().EmitDeviceStateChanged(_deviceId, Json::writeString(writer, updatedStates));
    }
    
    _linkQuality = jsonHasValue(_state, "linkquality") ? static_cast<uint8_t>(_state["linkquality"].asInt()) : 0;
    _lastSeen = static_cast<uint32_t>(std::time(nullptr));
}

