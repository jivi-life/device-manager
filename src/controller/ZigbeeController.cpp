#include "controller/ZigbeeController.h"

ZigbeeController::ZigbeeController(sdbus::IConnection& connection)
    : ControllerBase(connection, ZIGBEE_CONTROLLER_DBUS_PATH)
{
    LOG("Creating Zigbee Controller");
    registerMqttCallback();
}

ZigbeeController::~ZigbeeController() {
    LOG("Destroying Zigbee Controller");
    
    // PermitJoin 타이머 스레드 안전하게 종료
    permitjoinTimerThreadStop();
    if (_permitjoinTimerThread.joinable()) {
        _permitjoinTimerThread.join();
    }
}

void ZigbeeController::registerMqttCallback() {
    LOG("Registering Zigbee Controller Mqtt Callback");
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/devices", [this](const std::string& topic, const std::string& message) {
        this->onMqttDevices(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/response/device/remove", [this](const std::string& topic, const std::string& message) {
        this->onMqttDeviceRemove(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/response/permit_join", [this](const std::string& topic, const std::string& message) {
        this->onMqttPermitJoin(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/event", [this](const std::string& topic, const std::string& message) {
        this->onMqttEvent(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/state", [this](const std::string& topic, const std::string& message) {
        this->onMqttState(topic, message);
    });
    _mqttAdapter.registerCallback("onDeviceState", [this](const std::string& topic, const std::string& message) {
        this->onMqttDeviceState(topic, message);
    });

    _mqttAdapter.connect();
}

std::map<std::string, std::shared_ptr<ZigbeeDevice>> ZigbeeController::getDevicesMap() const {
    std::shared_lock<std::shared_mutex> lock(_devicesMapMutex);
    return _devicesMap;
}

ZigbeeDevice* ZigbeeController::GetDevice(const std::string& deviceId) {
    std::shared_lock<std::shared_mutex> lock(_devicesMapMutex);
    auto it = _devicesMap.find(deviceId);
    if(it != _devicesMap.end()) {
        return it->second.get();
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

dbus::ResultCode ZigbeeController::OnStartPairing(int32_t time) {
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

dbus::ResultCode ZigbeeController::OnStopPairing() {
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

bool ZigbeeController::permitjoinTimerThreadStart(int32_t time) {
    {
        std::lock_guard<std::mutex> lock(_permitjoinMutex);
        if (_permitjoinTimerThreadRunning) {
            return false;
        }
        
        // 이전 스레드가 있으면 정리
        if (_permitjoinTimerThread.joinable()) {
            _permitjoinTimerThread.join();
        }
        
        _permitjoinTimerThreadRunning = true;
    }
    
    _permitjoinTimerThread = std::thread([this, time]() {
        for (int remainTime = time; remainTime > 0; remainTime--) {
            {
                std::unique_lock<std::mutex> lock(_permitjoinMutex);
                // 1초 대기하면서 종료 신호 확인
                if (_permitjoinCondition.wait_for(lock, std::chrono::seconds(1), [this] {
                    return !_permitjoinTimerThreadRunning.load();
                })) {
                    // 종료 신호를 받음
                    break;
                }
            }
            
            if (_permitjoinTimerThreadRunning) {
                EmitPairingCountdown(remainTime);
            }
        }
        
        EmitPairingCountdown(0);
        _permitjoinTimerThreadRunning = false;
    });
    
    return true;
}

bool ZigbeeController::permitjoinTimerThreadStop() {
    {
        std::lock_guard<std::mutex> lock(_permitjoinMutex);
        if (!_permitjoinTimerThreadRunning) {
            return false;
        }
        _permitjoinTimerThreadRunning = false;
    }
    _permitjoinCondition.notify_one();
    return true;
}

void ZigbeeController::onMqttDevices(const std::string& topic, [[maybe_unused]] const std::string& message) {
    LOG("%s", topic.c_str());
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

            std::string deviceId = deviceJson["ieee_address"].asString();

            // 최적화: 이미 있으면 shared_lock만 쓰는 updateDevice 경로 사용 (동시성 유지)
            bool deviceExists = false;
            {
                std::shared_lock<std::shared_mutex> lock(_devicesMapMutex);
                deviceExists = (_devicesMap.find(deviceId) != _devicesMap.end());
            }

            if (!deviceExists) {
                addNewDevice(deviceJson);  // unique_lock 후 없을 때만 생성, 있으면 update
            } else {
                updateDevice(deviceJson);
            }
        }
    } catch (const std::exception& e) {
        ERROR("Error: %s", e.what());
    }
}

void ZigbeeController::addNewDevice(const Json::Value& deviceJson) {
    std::string deviceId = deviceJson["ieee_address"].asString();
    zigbee::device::Type deviceType = zigbee::device::Type::UNKNOWN;

    {
        std::unique_lock<std::shared_mutex> lock(_devicesMapMutex);
        auto it = _devicesMap.find(deviceId);
        if (it != _devicesMap.end()) {
            // 레이스로 이미 추가된 경우: unique_lock으로 보유 중이므로 여기서 바로 update (updateDevice 재호출로 인한 이중 잠금 방지)
            std::shared_ptr<ZigbeeDevice> device = it->second;
            lock.unlock();
            device->update(deviceJson);
            return;
        }
        std::unique_ptr<ZigbeeDevice> newDevice = std::make_unique<ZigbeeDevice>(deviceJson, *_connection);
        deviceType = newDevice->getType();
        _devicesMap[deviceId] = std::move(newDevice);
    }

    if (deviceType != zigbee::device::Type::COORDINATOR && deviceType != zigbee::device::Type::GROUP) {
        _mqttAdapter.addDeviceStateCallbackList(deviceId);
        if (_deviceIdNameMap->find(deviceId) == _deviceIdNameMap->end()) {
            DeviceAdded(deviceId);
        }
    }
}

void ZigbeeController::updateDevice(const Json::Value& deviceJson) {
    std::string deviceId = deviceJson["ieee_address"].asString();
    std::shared_ptr<ZigbeeDevice> device;
    {
        std::shared_lock<std::shared_mutex> lock(_devicesMapMutex);
        auto it = _devicesMap.find(deviceId);
        if (it != _devicesMap.end()) {
            device = it->second;
        } else {
            return; // 디바이스가 없으면 반환
        }
    }
    // mutex 범위 밖에서 update 호출 (shared_ptr로 device 참조를 안전하게 보유)
    device->update(deviceJson);
}

void ZigbeeController::onMqttDeviceRemove([[maybe_unused]] const std::string& topic, const std::string& message) {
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
    
    if (mqttPayload["status"].asString() == "ok") {
        std::string deviceId = mqttPayload["data"]["id"].asString();
        onDeviceRemoved(deviceId);
    }
}

void ZigbeeController::onMqttPermitJoin([[maybe_unused]] const std::string& topic, const std::string& message) {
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
    
    if (mqttPayload["status"].asString() == "ok") {
        bool value = mqttPayload["data"]["value"].asBool();
        if (value && jsonHasValue(mqttPayload["data"], "time")) {
            int time = mqttPayload["data"]["time"].asInt();
            permitjoinTimerThreadStart(time);
        } else {
            permitjoinTimerThreadStop();
        }
    }
}

void ZigbeeController::onMqttDeviceState(const std::string& topic, const std::string& message) {
    LOG("Device State: %s", message.c_str());
    std::string deviceId = topic.substr(topic.find_last_of('/') + 1);
    ZigbeeDevice* device = GetDevice(deviceId);
    if (device != nullptr) {
        device->updateState(message);
    }
}

bool ZigbeeController::jsonHasValue(const Json::Value& json, const std::string& key) {
    return json.isMember(key) && !json[key].isNull();
}

void ZigbeeController::onMqttEvent([[maybe_unused]] const std::string& topic, const std::string& message) {
    Json::Value mqttPayload;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(message);
    if (!Json::parseFromStream(builder, stream, &mqttPayload, &errors)) {
        ERROR("JSON Parse Error: %s", errors.c_str());
        return;
    }
    
    std::string eventType = mqttPayload["type"].asString();
    LOG("Event type: %s", eventType.c_str());
    
    if (eventType == "device_leave") {
        // {"data":{"friendly_name":"0x70b3d52b600bd4fa","ieee_address":"0x70b3d52b600bd4fa"},"type":"device_leave"}
        std::string deviceId = mqttPayload["data"]["ieee_address"].asString();
        onDeviceRemoved(deviceId);
    } else if (eventType == "device_joined") {
        // {"data":{"friendly_name":"0xa4c138adf3375fc3","ieee_address":"0xa4c138adf3375fc3"},"type":"device_joined"}
        LOG("Device joined: %s", message.c_str());
    } else if (eventType == "device_interview") {
        // {"data":{"friendly_name":"0xa4c138adf3375fc3","ieee_address":"0xa4c138adf3375fc3","status":"started"},"type":"device_interview"}
        // status 가 "successful" 이면 supported, definition 정보가 추가되어서 옴.
        LOG("Device interview: %s", message.c_str());
    } else if (eventType == "device_announce") {
        // {"data":{"friendly_name":"0xa4c138adf3375fc3","ieee_address":"0xa4c138adf3375fc3"},"type":"device_announce"}
        LOG("Device announce: %s", message.c_str());
    }
}

void ZigbeeController::onMqttState([[maybe_unused]] const std::string& topic, const std::string& message) {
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
    if (state == "online") {
        EmitControllerStateChanged(true);
    } else if (state == "offline") {
        EmitControllerStateChanged(false);
    }
}

void ZigbeeController::onDeviceRemoved(const std::string& deviceId) {
    zigbee::device::Type rmType = zigbee::device::Type::UNKNOWN;
    bool deviceFound = false;
    {
        std::unique_lock<std::shared_mutex> lock(_devicesMapMutex);
        auto it = _devicesMap.find(deviceId);
        if (it != _devicesMap.end()) {
            rmType = it->second->getType();
            _devicesMap.erase(it);  // Device 소멸 시 자동으로 DBus unexport
            deviceFound = true;
        }
    }
    
    if (deviceFound) {
        if (rmType != zigbee::device::Type::COORDINATOR && rmType != zigbee::device::Type::GROUP) {
            _mqttAdapter.removeDeviceStateCallbackList(deviceId);
            DeviceRemoved(deviceId);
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
