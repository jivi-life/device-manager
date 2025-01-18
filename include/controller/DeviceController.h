#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H

#include <vector>
#include <string>

#include "dbus/DBusSender.h"
#include "util/log.h"
#include "controller/device/Device.h"
#include "controller/ZigbeeController.h"
#include "controller/device/ZigbeeDevice.h"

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
    int32_t setDevice(const std::string& deviceId, const std::string& requestJson);
private:
    DBusSender& _dbusSender = DBusSender::getInstance();
    ZigbeeController* _zigbeeController;

    std::vector<std::string> getZigbeeDeviceIdList();
    std::vector<std::string> getMatterDeviceIdList();
    
    Device* getDevice(const std::string& deviceId);
};
#endif // DEVICE_CONTROLLER_H
