#ifndef ZIGBEE_CONTROLLER_H
#define ZIGBEE_CONTROLLER_H

#include <memory>
#include <map>
#include <variant>
#include "common/util/log.h"
#include "common/util/json.h"
#include "controller/device/ZigbeeDevice.h"
#include "mqtt/MqttAdapter.h"
#include "dbus/DBusSignalEmitter.h"
#include "common/dbus/dbus_defs.h"
#include "controller/BaseController.h"

class ZigbeeController : public BaseController {
public:
    ZigbeeController();
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    const std::map<std::string, std::unique_ptr<ZigbeeDevice>>& getDevicesMap() const;
    ZigbeeDevice* GetDevice(const std::string& deviceId);

protected:
    void HandleTask(const dbus::ControllerTask& task) override;

private:
    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
    DBusSignalEmitter& _dbusSender = DBusSignalEmitter::GetInstance();
    // Zigbee Device 목록
    std::map<std::string, std::unique_ptr<ZigbeeDevice>> _devicesMap; // key: _deviceId(=Z2M의 friendly_name), value: ZigbeeDevice

    // Zigbee Device join 허용 메소드
    dbus::ResultCode StartPermitJoin(const int32_t& time);
    dbus::ResultCode StopPermitJoin();
    // permitjoin timer thread
    std::atomic<bool> _permitjoinTimerThreadRunning{false};
    bool PermitjoinTimerThreadStart(const int32_t& time);
    bool PermitjoinTimerThreadStop();

    void AddNewDevice(const json& deviceJson);
    void UpdateDevice(const json& deviceJson);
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
    bool jsonHasValue(const json& json, const std::string& key);

    dbus::ResultCode checkResponseState(const std::string& responsePayload);
};

#endif // ZIGBEE_CONTROLLER_H