#include "controller/ZigbeeController.h"

ZigbeeController::ZigbeeController()
{
    // Constructor implementation
    LOG("Creating Zigbee Controller");
    registerMqttCallback();
}

ZigbeeController::~ZigbeeController() {
    LOG("Destroying Zigbee Controller");
}

void ZigbeeController::registerMqttCallback() {
    LOG("Registering Zigbee Controller Mqtt Callback");
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/devices", [this](const std::string& topic, const std::string& message) {
        this->MqttOnDevices(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/response/device/remove", [this](const std::string& topic, const std::string& message) {
        this->mqttOnDeviceRemove(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/response/permit_join", [this](const std::string& topic, const std::string& message) {
        this->mqttOnPermitJoin(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/event", [this](const std::string& topic, const std::string& message) {
        this->mqttOnEvent(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/state", [this](const std::string& topic, const std::string& message) {
        this->mqttOnState(topic, message);
    });
    _mqttAdapter.registerCallback("onDeviceState", [this](const std::string& topic, const std::string& message) {
        this->mqttOnDeviceState(topic, message);
    });

    _mqttAdapter.connect();
}

void ZigbeeController::HandleTask(const dbus::ControllerTask& task) {
    // TODO : 작업의 result code 처리. dbus::ResultCode 를 transaction id 사용(구현필요)해서 return 해줄것인가?
    switch(task.type) {
        case dbus::ControllerTaskType::PermitJoin:
            StartPermitJoin(std::get<dbus::PermitJoinInput>(task.data).time);
            break;
        case dbus::ControllerTaskType::PermitJoinStop:
            StopPermitJoin();
            break;
        case dbus::ControllerTaskType::RemoveDevice:
            RemoveDevice(std::get<dbus::RemoveDeviceInput>(task.data).deviceId, std::get<dbus::RemoveDeviceInput>(task.data).forceRemove, std::get<dbus::RemoveDeviceInput>(task.data).block);
            break;
        case dbus::ControllerTaskType::SetDevice:
            SetDevice(std::get<dbus::SetDeviceInput>(task.data).deviceId, std::get<dbus::SetDeviceInput>(task.data).setCommandJson);
            break;
        default:
            break;
    }
}

const std::map<std::string, std::shared_ptr<ZigbeeDevice>>& ZigbeeController::getDevicesMap() const {
    return _devicesMap;
}

ZigbeeDevice* ZigbeeController::GetDevice(const std::string& deviceId) {
    if(_devicesMap.find(deviceId) != _devicesMap.end()) {
        return _devicesMap.at(deviceId).get();
    }
    return nullptr;
}

dbus::ResultCode ZigbeeController::RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    // Request  : zigbee2mqtt/bridge/request/device/remove     => payload example) {"id":"거실조명","force":true,"block":false}
    // Response : zigbee2mqtt/bridge/response/device/remove    => payload example) {"data":{"block":false,"force":true,"id":"거실조명"},"status":"ok","transaction":"1234"}
    Json::Value removePayload;
    removePayload["id"] = deviceId;
    removePayload["force"] = forceRemove;
    removePayload["block"] = block;
    std::future<std::string> response = _mqttAdapter.publishWithTransactionResponse("zigbee2mqtt/bridge/request/device/remove", removePayload);
    return checkResponseState(response.get());
}

dbus::ResultCode ZigbeeController::StartPermitJoin(const int32_t& time) {
    LOG("Start Permit Join");
    Json::Value payload;
    payload["value"] = true;
    if(time > 0) {
        payload["time"] = time;
    }else{
        payload["time"] = 30;
    }

    if(_permitjoinTimerThreadRunning) {
        return dbus::ResultCode::ALREADY_RUNNING;
    } else {
        std::future<std::string> response = _mqttAdapter.publishWithTransactionResponse("zigbee2mqtt/bridge/request/permit_join", payload);
        return checkResponseState(response.get());
    }
}

dbus::ResultCode ZigbeeController::StopPermitJoin() {
    LOG("Stop Permit Join");
    Json::Value payload;
    payload["value"] = false;
    if(_permitjoinTimerThreadRunning) {
        std::future<std::string> response = _mqttAdapter.publishWithTransactionResponse("zigbee2mqtt/bridge/request/permit_join", payload);
        return checkResponseState(response.get());
    }else{
        return dbus::ResultCode::NOT_RUNNING;
    }
}

bool ZigbeeController::PermitjoinTimerThreadStart(const int32_t& time) {
    if(_permitjoinTimerThreadRunning) {
        return false;
    }
    _permitjoinTimerThreadRunning = true;
    std::thread([this, time]() {
        for(int remainTime = time; remainTime > 0; remainTime--) {
            if(_permitjoinTimerThreadRunning) {
                _dbusSender.EmitZigbeePermitJoinCountdown(remainTime);
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }else{
                break;
            }
        }
        _dbusSender.EmitZigbeePermitJoinCountdown(0);
        _permitjoinTimerThreadRunning = false;
    }).detach();
    return true;
}

bool ZigbeeController::PermitjoinTimerThreadStop() {
    if(!_permitjoinTimerThreadRunning) {
        return false;
    }
    _permitjoinTimerThreadRunning = false;
    return true;
}

void ZigbeeController::MqttOnDevices(const std::string& topic, const std::string& message) {
    LOG("%s",topic.c_str());
    try {
        // JSON 문자열을 JSON 객체로 파싱
        Json::Value devicesJson;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream stream(message);
        if (!Json::parseFromStream(builder, stream, &devicesJson, &errors)) {
            ERROR("JSON Parse Error: %s", errors.c_str());
            return;
        }
        
        // JSON 배열 반복 처리
        for (const Json::Value& deviceJson : devicesJson) {
            // 필수 필드 검증
            if (!deviceJson.isMember("friendly_name") || 
                !deviceJson.isMember("ieee_address") || 
                !deviceJson.isMember("type") ||
                !deviceJson.isMember("network_address")) {
                ERROR("Missing required fields in device data");
                continue;
            }

            std::string deviceId = deviceJson["friendly_name"].asString();
            if(_devicesMap.find(deviceId) == _devicesMap.end()) {
                // 새로운 디바이스 추가
                AddNewDevice(deviceJson);
            }else{
                // 이미 존재하는 디바이스 업데이트
                UpdateDevice(deviceJson);
            }
        }
    } catch (const std::exception& e) {
        ERROR("Error: %s", e.what());
    }
}

void ZigbeeController::AddNewDevice(const Json::Value& deviceJson) {
    std::shared_ptr<ZigbeeDevice> newDevice = std::make_shared<ZigbeeDevice>(deviceJson);
    std::string deviceId = newDevice->GetDeviceId();
    zigbee::device::Type deviceType = newDevice->getType();
    _devicesMap[deviceId] = newDevice;
    if(deviceType != zigbee::device::Type::COORDINATOR && deviceType != zigbee::device::Type::GROUP) {
        // Device 상태 수신 MQTT 콜백 등록
        _mqttAdapter.addDeviceStateCallbackList(deviceId);
        
        Json::Value deviceInfoJsonArray(Json::arrayValue);
        deviceInfoJsonArray.append(newDevice->GetDeviceInfoJson());
        // child device 확인
        if(newDevice->hasChildDevice()) {
            for(const auto& [endpointName, childDevice] : newDevice->getChildDeviceMap()) {
                _devicesMap[childDevice->GetDeviceId()] = childDevice;
                deviceInfoJsonArray.append(childDevice->GetDeviceInfoJson());
            }
        }
        
        // 이미 등록된 Device인지 확인 후 New Device 이벤트 발송
        if(_deviceIdNameMap->find(deviceId) == _deviceIdNameMap->end()) {
            for(auto& deviceInfoJson : deviceInfoJsonArray) {
                deviceInfoJson["deviceName"] = deviceInfoJson["deviceId"]; // 새로운 Device는 Name이 없으므로 friendly_name으로 설정
                DeviceAdded(deviceInfoJson["deviceId"].asString());
                // Device 추가 이벤트 발송
                Json::StreamWriterBuilder writer;
                writer["indentation"] = "";
                _dbusSender.EmitDeviceAdded(Json::writeString(writer, deviceInfoJson));
            }
        }
    }
}

void ZigbeeController::UpdateDevice(const Json::Value& deviceJson) {
    std::string deviceId = deviceJson["friendly_name"].asString();
    std::shared_ptr<ZigbeeDevice>& device = _devicesMap[deviceId];
    device->update(deviceJson);
}

void ZigbeeController::SetDevice(const std::string& deviceId, const std::string& setCommandJson) {
    ZigbeeDevice* device = GetDevice(deviceId);
    if(device != nullptr) {
        device->RequestSet(setCommandJson);
    }
}

void ZigbeeController::mqttOnDeviceRemove(const std::string& topic, const std::string& message) {
    LOG("Device Remove: %s", message.c_str());
    // {"data":{"block":false,"force":true,"id":"0x70b3d52b600bd4fa"},"status":"ok","transaction":"3c3w4-1"}
    Json::Value mqttPayload;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(message);
    if (!Json::parseFromStream(builder, stream, &mqttPayload, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    if(mqttPayload["status"].asString() == "ok") {
        std::string deviceId = mqttPayload["data"]["id"].asString();
        deviceRemoved(deviceId);
    }
}

void ZigbeeController::mqttOnPermitJoin(const std::string& topic, const std::string& message) {
    LOG("Permit Join: %s", message.c_str());
    // {"data":{"device":"0x70b3d52b600bd4fa","time":254,"value":false},"status":"ok","transaction":"rxxun-4"} OR {"data":{"time":10,"value":true},"status":"ok"}
    Json::Value mqttPayload;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(message);
    if (!Json::parseFromStream(builder, stream, &mqttPayload, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    if(mqttPayload["status"].asString() == "ok") {
        bool value = mqttPayload["data"]["value"].asBool();
        if(value && jsonHasValue(mqttPayload["data"], "time")) {
            int time = mqttPayload["data"]["time"].asInt();
            PermitjoinTimerThreadStart(time);
        }else{
            PermitjoinTimerThreadStop();
        }
    }
}

void ZigbeeController::mqttOnDeviceState(const std::string& topic, const std::string& message) {
    LOG("Device State: %s", message.c_str());
    std::string deviceId = topic.substr(topic.find_last_of('/') + 1);
    ZigbeeDevice* device = GetDevice(deviceId);
    if(device != nullptr) {
        device->updateState(message);
        _dbusSender.EmitDeviceStateNotify(deviceId, message);
    }
}

bool ZigbeeController::jsonHasValue(const Json::Value& json, const std::string& key) {
    return json.isMember(key) && !json[key].isNull();
}

void ZigbeeController::mqttOnEvent(const std::string& topic, const std::string& message) {
    Json::Value mqttPayload;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(message);
    if (!Json::parseFromStream(builder, stream, &mqttPayload, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    TEST("Event type: %s", mqttPayload["type"].asString().c_str());
    if(mqttPayload["type"].asString() == "device_leave") {
        // {"data":{"friendly_name":"0x70b3d52b600bd4fa","ieee_address":"0x70b3d52b600bd4fa"},"type":"device_leave"}
        std::string deviceId = mqttPayload["data"]["friendly_name"].asString();
        deviceRemoved(deviceId);
    }else if (mqttPayload["type"].asString() == "device_joined") {
        // {"data":{"friendly_name":"0xa4c138adf3375fc3","ieee_address":"0xa4c138adf3375fc3"},"type":"device_joined"}
        // TEST("Device joined: %s", message.c_str());
    }else if (mqttPayload["type"].asString() == "device_interview") {
        // {"data":{"friendly_name":"0xa4c138adf3375fc3","ieee_address":"0xa4c138adf3375fc3","status":"started"},"type":"device_interview"}
        // status 가 "successful" 이면 supported, definition 정보가 추가되어서 옴.
        // TEST("Device interview: %s", message.c_str());
    }else if (mqttPayload["type"].asString() == "device_announce") {
        // {"data":{"friendly_name":"0xa4c138adf3375fc3","ieee_address":"0xa4c138adf3375fc3"},"type":"device_announce"}
        // TEST("Device announce: %s", message.c_str());
    }
}

void ZigbeeController::mqttOnState(const std::string& topic, const std::string& message) {
    LOG("State: %s", message.c_str());
    // {"state":"offline"} , {"state":"online"}
    Json::Value mqttPayload;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(message);
    if (!Json::parseFromStream(builder, stream, &mqttPayload, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    std::string state = mqttPayload["state"].asString();
    if(state == "online") {
        _dbusSender.EmitZigbeeStateChanged(true);
    }else if(state == "offline") {
        _dbusSender.EmitZigbeeStateChanged(false);
    }
}

void ZigbeeController::deviceRemoved(const std::string& deviceId) {
    if(_devicesMap.find(deviceId) != _devicesMap.end()) {
        zigbee::device::Type rmType = _devicesMap.at(deviceId)->getType();
        _devicesMap.erase(deviceId);
        if(rmType != zigbee::device::Type::COORDINATOR && rmType != zigbee::device::Type::GROUP) {
            _mqttAdapter.removeDeviceStateCallbackList(deviceId);
            DeviceRemoved(deviceId);
            _dbusSender.EmitDeviceRemoved(deviceId);
        }
    }
}

dbus::ResultCode ZigbeeController::checkResponseState(const std::string& responsePayload) {
    Json::Value responseJson;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(responsePayload);
    if (!Json::parseFromStream(builder, stream, &responseJson, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return dbus::ResultCode::UNKNOWN_ERROR;
    }
    
    std::string responseStatus = responseJson["status"].asString();
    
    if(responseStatus == "ok") {
        return dbus::ResultCode::SUCCESS;
    }else{
        if(responseStatus == "timeout") {
            return dbus::ResultCode::RESPONSE_TIMEOUT;
        }else{
            return dbus::ResultCode::UNKNOWN_ERROR;
        }
    }
}
