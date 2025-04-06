#ifndef ZIGBEE_CONTROLLER_H
#define ZIGBEE_CONTROLLER_H

#include <memory>
#include <map>
#include "util/log.h"
#include "util/json.h"
#include "controller/device/ZigbeeDevice.h"
#include "mqtt/MqttAdapter.h"
#include "dbus/DBusSender.h"
#include "dbus/dbus_defs.h"
#include "controller/ControllerBase.h"

class ZigbeeController : public Controller {
public:
    ZigbeeController(const std::map<std::string, std::string>& deviceIdNameMap
            , DeviceAddRemoveCallback addCallback
            , DeviceAddRemoveCallback removeCallback);
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    // Zigbee Device join 허용 메소드
    dbus::ResultCode startPermitJoin(const int32_t& time) override;
    dbus::ResultCode stopPermitJoin() override;

    dbus::ResultCode removeDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);

    const std::map<std::string, std::unique_ptr<ZigbeeDevice>>& getDevicesMap() const;
    ZigbeeDevice* getDevice(const std::string& deviceId);

private:
    MqttAdapter& _mqttAdapter = MqttAdapter::getInstance();
    DBusSender& _dbusSender = DBusSender::getInstance();
    // Zigbee Device 목록
    std::map<std::string, std::unique_ptr<ZigbeeDevice>> _devicesMap; // key: _deviceId(=Z2M의 friendly_name), value: ZigbeeDevice

    // permitjoin timer thread
    std::atomic<bool> _permitjoinTimerThreadRunning{false};
    bool permitjoinTimerThreadStart(const int32_t& time);
    bool permitjoinTimerThreadStop();

    void addNewDevice(const json& deviceJson);
    void updateDevice(const json& deviceJson);
    void deviceRemoved(const std::string& deviceId);

    // MQTT 콜백 등록
    void registerMqttCallback();
    // MQTT 메시지 처리 콜백들
    void mqttOnDevices(const std::string& topic, const std::string& message);
    void mqttOnDeviceRemove(const std::string& topic, const std::string& message);
    void mqttOnPermitJoin(const std::string& topic, const std::string& message);
    void mqttOnDeviceState(const std::string& topic, const std::string& message);
    void mqttOnEvent(const std::string& topic, const std::string& message);
    void mqttOnState(const std::string& topic, const std::string& message);
    bool jsonHasValue(const json& json, const std::string& key);

    dbus::ResultCode checkResponseState(const std::string& responsePayload);
};

#endif // ZIGBEE_CONTROLLER_H