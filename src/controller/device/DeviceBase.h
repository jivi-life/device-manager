#ifndef DEVICE_H
#define DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include "util/json.h"
#include "common/dbus/dbus_defs.h"
#include <json/json.h>

class Device {
public:
    virtual ~Device() = default;
    virtual dbus::ResultCode RequestSet(const std::string& requestJson) = 0;

    // getter
    std::string GetDeviceId() const {
        return _deviceId;
    }
    std::string GetProtocolType() const {
        return _protocolType;
    }
    virtual json GetDeviceInfoJson() const = 0;
    virtual Json::Value GetDeviceStateJson() const = 0;
protected:
    std::string _deviceId; // 고정값. 디바이스 고유 식별자.
    std::string _protocolType; // 고정값. "Zigbee", "Matter" 둘 중 하나.
};
#endif // DEVICE_H