#ifndef ZIGBEE_CONTROLLER_H
#define ZIGBEE_CONTROLLER_H

#include <memory>
#include <map>
#include "util/log.h"
#include "util/json.h"
#include "controller/device/ZigbeeDevice.h"
#include "adapter/MqttAdapter.h"
#include "util/json.h"
#include "dbus/DBusSender.h"

class ZigbeeController {
public:
    ZigbeeController();
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    // Zigbee Device join 허용 메소드
    void startPermitJoin(const int32_t& time);
    void stopPermitJoin();
    std::vector<std::string> getDeviceIdList();

    // FOR TEST
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request);
    void TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload);

private:
    MqttAdapter& _mqttAdapter = MqttAdapter::getInstance();
    DBusSender& _dbusSender = DBusSender::getInstance();
    // Zigbee Device 목록
    std::map<std::string, std::unique_ptr<ZigbeeDevice>> _devices; // key: deviceId(Z2M의 friendly_name), value: ZigbeeDevice

    // Zigbee Device 목록 복구
    void restoreData();
    // MQTT 콜백 등록
    void registerMqttCallback();
    // MQTT 메시지 처리 콜백들
    void onDevices(const std::string& topic, const std::string& message);
    void onDeviceRemove(const std::string& topic, const std::string& message);
    void onPermitJoin(const std::string& topic, const std::string& message);
    void onDeviceState(const std::string& topic, const std::string& message);
    void onEvent(const std::string& topic, const std::string& message);
    void onState(const std::string& topic, const std::string& message);
    bool jsonHasValue(const json& json, const std::string& key);

    void removeDevice(const std::string& deviceId);
};

#endif // ZIGBEE_CONTROLLER_H