#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include <memory>
#include <sdbus-c++/sdbus-c++.h>
#include "shared_core/dbus/devicemanager/server/DeviceManager.Device-glue.h"
#include "shared_core/util/dbus_defs.h"
#include <json/json.h>

#define DEVICE_DBUS_PATH_PREFIX "/com/jivi/DeviceManager/Device/"

class DeviceBase : public sdbus::AdaptorInterfaces<com::jivi::DeviceManager::Device_adaptor> {
public:
    DeviceBase(sdbus::IConnection& connection, const std::string& deviceId);
    virtual ~DeviceBase();

    // getter
    std::string GetDeviceId() const {
        return _deviceId;
    }
    std::string GetProtocolType() const {
        return _protocolType;
    }
    std::string GetDbusObjectPath() const {
        return _dbusObjectPath;
    }
    virtual Json::Value GetDeviceInfoJson() const = 0;

    // endpointId -> endpointPath 목록 (Device DBus method GetEndpointIdPathList에서 사용)
    virtual std::map<std::string, std::string> GetEndpointIdPathMap() const {
        return {};
    }

    // Device name 관련
    dbus::ResultCode SetDeviceName(const std::string& deviceName);
    dbus::ResultCode GetDeviceName(std::string& deviceName) const;
    void EmitNameChanged(const std::string& deviceName);

protected:
    // DBus adaptor 가상 함수 구현
    std::string GetInfo() override;
    std::map<std::string, std::string> GetEndpointIdPathList() override;
    int32_t SetName(const std::string& deviceName) override;
    std::tuple<std::string, int32_t> GetName() override;

protected:
    std::string _deviceId;       // 고정값. 디바이스 고유 식별자.
    std::string _protocolType;   // 고정값. "Zigbee", "Matter" 둘 중 하나.
    std::string _deviceName;     // 사용자가 설정한 디바이스 이름
    std::string _dbusObjectPath;
};
