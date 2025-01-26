#ifndef DEVICE_H
#define DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include "util/json.h"
#include "dbus/dbus.h"
class Device {
public:
    virtual ~Device() = default;
    virtual dbus::ResultCode requestSet(const std::string& requestJson) = 0;

    // getter
    std::string getDeviceId() const {
        return _deviceId;
    }
    std::string getDeviceName() const {
        return _deviceName;
    }
    std::string getProtocolType() const {
        return _protocolType;
    }
    virtual json getDeviceInfoJson() const = 0;

    // setter
    virtual bool setDeviceName(const std::string& deviceName) = 0;

protected:
    std::string _deviceId; // 고정값. 디바이스 고유 식별자.
    std::string _deviceName; // 변경 가능. 디바이스 이름.
    std::string _protocolType; // 고정값. "Zigbee", "Matter" 둘 중 하나.
};
#endif // DEVICE_H
