#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H

#include <vector>
#include <string>

#include "dbus/DBusSender.h"
#include "util/log.h"
#include "controller/ZigbeeController.h"
#include "adapter/MqttAdapter.h"

class DeviceController {
public:
    DeviceController();
    ~DeviceController();

    // 복사 및 할당 방지
    DeviceController(const DeviceController&) = delete;
    DeviceController& operator=(const DeviceController&) = delete;

    void init();
    std::vector<std::string> getDeviceIdList();
    void startZigbeePermitJoin(const int32_t& time);
    void stopZigbeePermitJoin();
    void removeDevice(const std::string& deviceId);
    void setDevice(const std::string& deviceId, const std::string& feature, const std::string& value);
private:
    DBusSender& _dbusSender = DBusSender::getInstance();
    ZigbeeController* _zigbeeController;
};
#endif // DEVICE_CONTROLLER_H
