#ifndef ZIGBEE_CONTROLLER_H
#define ZIGBEE_CONTROLLER_H

#include <memory>
#include <map>
#include "util/log.h"
#include "util/json.h"
#include "controller/device/ZigbeeDevice.h"
#include "adapter/MqttAdapter.h"

class ZigbeeController {
public:
    ZigbeeController(MqttAdapter& adapter);
    ~ZigbeeController();
    // 복사 및 할당 방지
    ZigbeeController(const ZigbeeController&) = delete;
    ZigbeeController& operator=(const ZigbeeController&) = delete;

    void StartPermitJoin();
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request);
    void TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload);

private:
    MqttAdapter& mqttAdapter;
    std::map<std::string, std::unique_ptr<ZigbeeDevice>> devices;

    void restoreData();
    void registerMqttCallback();
    void onDevices(const std::string& topic, const std::string& message);
    void onDeviceRemove(const std::string& topic, const std::string& message);
    void onPermitJoin(const std::string& topic, const std::string& message);
    void onDeviceState(const std::string& topic, const std::string& message);
};

#endif // ZIGBEE_CONTROLLER_H