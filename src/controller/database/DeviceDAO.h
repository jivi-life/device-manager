#pragma once

#include "controller/database/Database.h"
#include "controller/database/device.obx.hpp"

#include <string>
#include <map>
#include <optional>
#include "common/util/log.h"

class DeviceDAO {
public:
    DeviceDAO();
    ~DeviceDAO() = default;
    
    // Get All DeviceId, DeviceName
    std::map<std::string, std::string> ReadAllDevicesIdName();
    
    // Insert or Update DeviceId, DeviceName
    void InsertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName);
    
    // Delete Device by deviceId
    void DeleteDevice(const std::string& deviceId);
    
    // Get Device by deviceId
    std::optional<DeviceIdName> GetDeviceByDeviceId(const std::string& deviceId);

private:
    obx::Box<DeviceIdName> _box;
};
