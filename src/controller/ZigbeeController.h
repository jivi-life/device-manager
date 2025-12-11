#pragma once

#include <memory>
#include <map>
#include <variant>
#include "common/util/log.h"
#include <json/json.h>
#include "controller/device/ZigbeeDevice.h"
#include "controller/device/ZigbeeChildDevice.h"
#include "mqtt/MqttAdapter.h"
#include "common/dbus/dbus_defs.h"
#include "controller/BaseController.h"

#define ZIGBEE_CONTROLLER_DBUS_PATH "/com/jivi/DeviceManager/ZigbeeController"

class ZigbeeController : public BaseController {
public:
    ZigbeeController(GDBusConnection* connection);
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    const std::map<std::string, std::shared_ptr<ZigbeeDevice>>& getDevicesMap() const;
    ZigbeeDevice* GetDevice(const std::string& deviceId);

protected:
    void HandleTask(const dbus::ControllerTask& task) override;

    dbus::ResultCode OnStartPairing(int32_t time) override;
    dbus::ResultCode OnStopPairing() override;

private:
    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
    // Zigbee Device 목록
    std::map<std::string, std::shared_ptr<ZigbeeDevice>> _devicesMap; // key: _deviceId(=Z2M의 friendly_name), value: ZigbeeDevice

    // permitjoin timer thread
    std::atomic<bool> _permitjoinTimerThreadRunning{false};
    bool PermitjoinTimerThreadStart(const int32_t& time);
    bool PermitjoinTimerThreadStop();

    void AddNewDevice(const Json::Value& deviceJson);
    void UpdateDevice(const Json::Value& deviceJson);
    void deviceRemoved(const std::string& deviceId);

    dbus::ResultCode RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
    void SetDevice(const std::string& deviceId, const std::string& setCommandJson);

    // MQTT 콜백 등록
    void registerMqttCallback();
    // MQTT 메시지 처리 콜백들
    void MqttOnDevices(const std::string& topic, const std::string& message);
    void mqttOnDeviceRemove(const std::string& topic, const std::string& message);
    void mqttOnPermitJoin(const std::string& topic, const std::string& message);
    void mqttOnDeviceState(const std::string& topic, const std::string& message);
    void mqttOnEvent(const std::string& topic, const std::string& message);
    void mqttOnState(const std::string& topic, const std::string& message);
    bool jsonHasValue(const Json::Value& json, const std::string& key);

    dbus::ResultCode checkResponseState(const std::string& responsePayload);
};
