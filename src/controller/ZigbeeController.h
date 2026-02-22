#pragma once

#include <memory>
#include <map>
#include <variant>
#include <shared_mutex>
#include <condition_variable>
#include "shared_core/common/util/log.h"
#include <json/json.h>
#include "controller/device/ZigbeeDevice.h"
#include "mqtt/MqttAdapter.h"
#include "shared_core/common/dbus_defs.h"
#include "controller/ControllerBase.h"

#define ZIGBEE_CONTROLLER_DBUS_PATH "/com/jivi/DeviceManager/ZigbeeController"

class ZigbeeController : public ControllerBase {
public:
    ZigbeeController(sdbus::IConnection& connection);
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    std::map<std::string, std::shared_ptr<ZigbeeDevice>> getDevicesMap() const;
    ZigbeeDevice* GetDevice(const std::string& deviceId);
    
    dbus::ResultCode RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
protected:
    dbus::ResultCode OnStartPairing(int32_t time) override;
    dbus::ResultCode OnStopPairing() override;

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

    void addNewDevice(const Json::Value& deviceJson);
    void updateDevice(const Json::Value& deviceJson);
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
    bool jsonHasValue(const Json::Value& json, const std::string& key);

    dbus::ResultCode checkResponseState(const std::string& responsePayload);
};
