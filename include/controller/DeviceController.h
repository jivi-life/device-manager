#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H

#include <vector>
#include <string>

#include "dbus/DBusSender.h"
#include "dbus/dbus.h"
#include "util/log.h"
#include "util/json.h"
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

    std::map<std::string, std::string> getDeviceIdNameList();
    json getDeviceInfoJson(const std::string& deviceId);
    dbus::ResultCode setDevice(const std::string& deviceId, const std::string& requestJson);
    dbus::ResultCode setDeviceName(const std::string& deviceId, const std::string& deviceName);
    
    dbus::ResultCode startZigbeePermitJoin(const int32_t& time);
    dbus::ResultCode stopZigbeePermitJoin();
    dbus::ResultCode startMatterPermitJoin(const int32_t& time);
    dbus::ResultCode stopMatterPermitJoin();
    
    dbus::ResultCode removeDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
private:
    DBusSender& _dbusSender = DBusSender::getInstance();
    ZigbeeController* _zigbeeController;
    
    Device* getDevice(const std::string& deviceId);
};
#endif // DEVICE_CONTROLLER_H
