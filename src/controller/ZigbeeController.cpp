#include "controller/ZigbeeController.h"

#include "device/DeviceBase.h"        // device::regstate
#include "insight/InsightManager.h"

ZigbeeController::ZigbeeController()
    : ControllerBase("Zigbee")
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

std::shared_ptr<ZigbeeDevice> ZigbeeController::GetDeviceShared(const std::string& deviceId) {
    std::shared_lock<std::shared_mutex> lock(_devicesMapMutex);
    auto it = _devicesMap.find(deviceId);
    if (it != _devicesMap.end()) {
        return it->second;
    }
    return nullptr;
}

void ZigbeeController::RestoreDevice(const devicedb::DeviceSnapshot& snap) {
    {
        std::unique_lock<std::shared_mutex> lock(_devicesMapMutex);
        if (_devicesMap.find(snap.deviceId) != _devicesMap.end()) return; // z2m가 이미 채움
        _devicesMap[snap.deviceId] = std::make_shared<ZigbeeDevice>(snap);
    }
    LOG("Restored device from DB: %s (state=%s)", snap.deviceId.c_str(), snap.registrationState.c_str());
    // 복원된 기기도 z2m 연결 시 상태 수신을 위해 콜백 등록(Coordinator/Group 제외).
    if (snap.type != "Coordinator" && snap.type != "Group") {
        _mqttAdapter.addDeviceStateCallbackList(snap.deviceId);
    }

    // 중간상태는 이어서 자동 재개한다(저장값은 그대로 복원하되 분석을 마저 진행).
    //  - insighting: 1차부터 재요청(→ ready → done 연쇄)
    //  - ready     : 2차만 재요청(→ done)
    //  - done      : 완료, 재개 없음
    //  - interviewing: z2m 재연결 시 maybeAdvanceFromInterview가 구동(여기선 재개 안 함)
    if (snap.registrationState == device::regstate::INSIGHTING) {
        InsightManager::GetInstance().RequestInsightServiceTrans(snap.deviceId);
    } else if (snap.registrationState == device::regstate::READY) {
        InsightManager::GetInstance().RequestInsightServiceExposePrty(snap.deviceId);
    }
}

core::ResultCode ZigbeeController::RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    // Request  : zigbee2mqtt/bridge/request/device/remove     => payload example) {"id":"거실조명","force":true,"block":false}
    // Response : zigbee2mqtt/bridge/response/device/remove    => payload example) {"data":{"block":false,"force":true,"id":"거실조명"},"status":"ok","transaction":"1234"}
    nlohmann::json removePayload;
    removePayload["id"] = deviceId;
    removePayload["force"] = forceRemove;
    removePayload["block"] = block;
    std::future<std::string> response = _mqttAdapter.publishWithTransactionResponse("zigbee2mqtt/bridge/request/device/remove", removePayload);
    return checkResponseState(response.get());
}

core::ResultCode ZigbeeController::OnStartPairing(int32_t time) {
    LOG("Start Permit Join");
    nlohmann::json payload;
    payload["value"] = true;
    if(time > 0) {
        payload["time"] = time;
    }else{
        payload["time"] = 30;
    }

    if(_permitjoinTimerThreadRunning) {
        return core::ResultCode::ALREADY_RUNNING;
    } else {
        std::future<std::string> response = _mqttAdapter.publishWithTransactionResponse("zigbee2mqtt/bridge/request/permit_join", payload);
        return checkResponseState(response.get());
    }
}

core::ResultCode ZigbeeController::OnStopPairing() {
    LOG("Stop Permit Join");
    nlohmann::json payload;
    payload["value"] = false;
    if(_permitjoinTimerThreadRunning) {
        std::future<std::string> response = _mqttAdapter.publishWithTransactionResponse("zigbee2mqtt/bridge/request/permit_join", payload);
        return checkResponseState(response.get());
    }else{
        return core::ResultCode::NOT_RUNNING;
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
    // JSON 문자열을 JSON 객체로 파싱
    nlohmann::json devicesJson = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (devicesJson.is_discarded() || !devicesJson.is_array()) {
        ERROR("JSON Parse Error: %s", message.c_str());
        return;
    }

    // JSON 배열 반복 처리
    for (const nlohmann::json& deviceJson : devicesJson) {
        // 필수 필드 검증
        if (!deviceJson.contains("friendly_name") ||
            !deviceJson.contains("ieee_address") ||
            !deviceJson.contains("type") ||
            !deviceJson.contains("network_address")) {
            ERROR("Missing required fields in device data");
            continue;
        }

        std::string deviceId = deviceJson.value("ieee_address", std::string{});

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
}

void ZigbeeController::addNewDevice(const nlohmann::json& deviceJson) {
    std::string deviceId = deviceJson.value("ieee_address", std::string{});
    zigbee::device::Type deviceType = zigbee::device::Type::UNKNOWN;
    std::shared_ptr<ZigbeeDevice> device;
    bool isNewDevice = false;

    {
        std::unique_lock<std::shared_mutex> lock(_devicesMapMutex);
        auto it = _devicesMap.find(deviceId);
        if (it != _devicesMap.end()) {
            device = it->second;
        } else {
            device = std::make_shared<ZigbeeDevice>(deviceJson);
            deviceType = device->getType();
            _devicesMap[deviceId] = device;
            isNewDevice = true;
        }
    }

    if (!isNewDevice) {
        device->update(deviceJson);
    }

    device->SetOnline(true);

    if (isNewDevice) {
        if (deviceType != zigbee::device::Type::COORDINATOR && deviceType != zigbee::device::Type::GROUP) {
            _mqttAdapter.addDeviceStateCallbackList(deviceId);
            if (_deviceIdNameMap->find(deviceId) == _deviceIdNameMap->end()) {
                DeviceAdded(deviceId);
            }
        }
    }
}

void ZigbeeController::updateDevice(const nlohmann::json& deviceJson) {
    std::string deviceId = deviceJson.value("ieee_address", std::string{});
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
    device->SetOnline(true);
}

void ZigbeeController::onMqttDeviceRemove([[maybe_unused]] const std::string& topic, const std::string& message) {
    LOG("Device Remove: %s", message.c_str());
    // {"data":{"block":false,"force":true,"id":"0x70b3d52b600bd4fa"},"status":"ok","transaction":"3c3w4-1"}
    nlohmann::json mqttPayload = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (mqttPayload.is_discarded()) {
        ERROR("JSON Parse Error: %s", message.c_str());
        return;
    }

    if (mqttPayload.value("status", std::string{}) == "ok" && mqttPayload.contains("data")) {
        std::string deviceId = mqttPayload["data"].value("id", std::string{});
        onDeviceRemoved(deviceId);
    }
}

void ZigbeeController::onMqttPermitJoin([[maybe_unused]] const std::string& topic, const std::string& message) {
    LOG("Permit Join: %s", message.c_str());
    // {"data":{"device":"0x70b3d52b600bd4fa","time":254,"value":false},"status":"ok","transaction":"rxxun-4"} OR {"data":{"time":10,"value":true},"status":"ok"}
    nlohmann::json mqttPayload = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (mqttPayload.is_discarded()) {
        ERROR("JSON Parse Error: %s", message.c_str());
        return;
    }

    if (mqttPayload.value("status", std::string{}) == "ok" && mqttPayload.contains("data")) {
        const nlohmann::json& data = mqttPayload["data"];
        bool value = data.contains("value") && data["value"].is_boolean() ? data["value"].get<bool>() : false;
        if (value && jsonHasValue(data, "time")) {
            int time = data["time"].get<int>();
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
        device->SetOnline(true);
        device->updateState(message);
    }
}

bool ZigbeeController::jsonHasValue(const nlohmann::json& json, const std::string& key) {
    return json.contains(key) && !json[key].is_null();
}

void ZigbeeController::onMqttEvent([[maybe_unused]] const std::string& topic, const std::string& message) {
    nlohmann::json mqttPayload = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (mqttPayload.is_discarded()) {
        ERROR("JSON Parse Error: %s", message.c_str());
        return;
    }

    std::string eventType = mqttPayload.value("type", std::string{});
    LOG("Event type: %s", eventType.c_str());

    if (eventType == "device_leave") {
        // {"data":{"friendly_name":"0x70b3d52b600bd4fa","ieee_address":"0x70b3d52b600bd4fa"},"type":"device_leave"}
        std::string deviceId = mqttPayload.contains("data") ? mqttPayload["data"].value("ieee_address", std::string{}) : std::string{};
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
    nlohmann::json mqttPayload = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (mqttPayload.is_discarded()) {
        ERROR("JSON Parse Error: %s", message.c_str());
        return;
    }

    std::string state = mqttPayload.value("state", std::string{});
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

core::ResultCode ZigbeeController::checkResponseState(const std::string& responsePayload) {
    nlohmann::json responseJson = nlohmann::json::parse(responsePayload, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (responseJson.is_discarded()) {
        ERROR("JSON Parse Error: %s", responsePayload.c_str());
        return core::ResultCode::UNKNOWN_ERROR;
    }

    std::string responseStatus = responseJson.value("status", std::string{});

    if(responseStatus == "ok") {
        return core::ResultCode::SUCCESS;
    }else{
        if(responseStatus == "timeout") {
            return core::ResultCode::RESPONSE_TIMEOUT;
        }else{
            return core::ResultCode::UNKNOWN_ERROR;
        }
    }
}
