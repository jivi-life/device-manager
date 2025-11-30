#pragma once

#include <memory>
#include <string>
#include "controller/device/ZigbeeDevice.h"
#include <json/json.h>

// Forward declaration to avoid circular dependency
class ZigbeeDevice;

class ZigbeeChildDevice : public ZigbeeDevice {
public:
    ZigbeeChildDevice(std::shared_ptr<ZigbeeDevice> parent, const std::string& endpointName);
    ~ZigbeeChildDevice();

    // Override methods
    dbus::ResultCode RequestSet(const std::string& requestJson) override;
    Json::Value GetDeviceInfoJson() const override;
    
    // Hiding parent method (not virtual in parent)
    void updateState(const std::string& stateJsonString);
    
    // Getter
    std::string getEndpointName() const { return _endpointName; }

private:
    std::shared_ptr<ZigbeeDevice> _parentDevice;
    std::string _endpointName;
    
    // Child device는 parent의 friendlyName을 사용하므로 별도로 저장
    std::string _parentFriendlyName;
    std::string _parentIeeeAddr;
};

