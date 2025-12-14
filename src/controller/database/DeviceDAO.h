#pragma once

#include "controller/database/DeviceManager.obx.hpp"
#include "common/objectbox-c/include/objectbox.hpp"
#include "controller/database/objectbox-model.h"

#include <string>
#include <map>
#include <optional>
#include <memory>
#include <stdexcept>
#include "common/util/log.h"

class DeviceDAO {
public:
    static DeviceDAO& GetInstance();
    
    // Get All DeviceId, DeviceName
    std::map<std::string, std::string> ReadAllDevicesIdName();
    
    // Insert or Update DeviceId, DeviceName
    void InsertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName);
    
    // Delete Device by deviceId
    void DeleteDevice(const std::string& deviceId);
    
    // Get Device by deviceId
    std::optional<DeviceIdName> GetDeviceByDeviceId(const std::string& deviceId);
    
    // Get All EndpointId, EndpointName
    std::map<std::pair<std::string, std::string>, std::string> ReadAllEndpointsIdName();
    
    // Insert or Update EndpointId, EndpointName
    void InsertOrUpdateEndpointIdName(const std::string& deviceId, const std::string& endpointId, const std::string& endpointName);
    
    // Get Endpoint by deviceId and endpointId
    std::optional<EndpointIdName> GetEndpointByDeviceIdAndEndpointId(const std::string& deviceId, const std::string& endpointId);
    
    // Delete Endpoint by deviceId and endpointId
    void DeleteEndpoint(const std::string& deviceId, const std::string& endpointId);
    
    bool IsInitialized() const;

private:
    DeviceDAO();
    ~DeviceDAO();

    DeviceDAO(const DeviceDAO&) = delete;
    DeviceDAO& operator=(const DeviceDAO&) = delete;

    void Initialize(const std::string& dbPath);
    obx::Store& GetStore();

    std::unique_ptr<obx::Store> _store;
    std::optional<obx::Box<DeviceIdName>> _deviceBox;
    std::optional<obx::Box<EndpointIdName>> _endpointBox;
};
