#ifndef DEVICE_DAO_H
#define DEVICE_DAO_H

#include "controller/database/Database.h"

#include <string>
#include <map>
#include "common/util/log.h"

class DeviceDAO {
public:
    // Get All DeviceId, DeviceName
    std::map<std::string, std::string> readAllDevicesIdName();
    // Insert or Update DeviceId, DeviceName
    void insertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName);
    void deleteDevice(const std::string& deviceId);
};

#endif