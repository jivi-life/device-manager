#pragma once

#include <memory>
#include <map>
#include <variant>
#include <shared_mutex>
#include <condition_variable>
#include "jivi_core/common/util/log.h"
#include <nlohmann/json.hpp>
#include "device/ZigbeeDevice.h"
#include "mqtt/MqttAdapter.h"
#include "jivi_core/common/result_code.h"
#include "controller/ControllerBase.h"

class ZigbeeController : public ControllerBase {
public:
    ZigbeeController();
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    std::map<std::string, std::shared_ptr<ZigbeeDevice>> getDevicesMap() const;
    ZigbeeDevice* GetDevice(const std::string& deviceId);

    core::ResultCode RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
protected:
    core::ResultCode OnStartPairing(int32_t time) override;
    core::ResultCode OnStopPairing() override;

private:
    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
    // Zigbee Device 목록
    mutable std::shared_mutex _devicesMapMutex; // _devicesMap 접근 보호용 mutex
    std::map<std::string, std::shared_ptr<ZigbeeDevice>> _devicesMap; // key: _deviceId(=Z2M의 ieee_address), value: ZigbeeDevice

    // permitjoin timer thread
    std::atomic<bool> _permitjoinTimerThreadRunning{false};
    std::thread _permitjoinTimerThread;
    std::mutex _permitjoinMutex;
    std::condition_variable _permitjoinCondition;
    bool permitjoinTimerThreadStart(int32_t time);
    bool permitjoinTimerThreadStop();

    void addNewDevice(const nlohmann::json& deviceJson);
    void updateDevice(const nlohmann::json& deviceJson);
    void onDeviceRemoved(const std::string& deviceId);

    // MQTT 콜백 등록
    void registerMqttCallback();
    // MQTT 메시지 처리 콜백들 (네이밍 통일: onMqtt*)
    void onMqttDevices(const std::string& topic, const std::string& message);
    void onMqttDeviceRemove(const std::string& topic, const std::string& message);
    void onMqttPermitJoin(const std::string& topic, const std::string& message);
    void onMqttDeviceState(const std::string& topic, const std::string& message);
    void onMqttEvent(const std::string& topic, const std::string& message);
    void onMqttState(const std::string& topic, const std::string& message);
    bool jsonHasValue(const nlohmann::json& json, const std::string& key);

    core::ResultCode checkResponseState(const std::string& responsePayload);
};
