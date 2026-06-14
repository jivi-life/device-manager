#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/model/devicemanager/Device.h"

class DeviceBase {
public:
    explicit DeviceBase(const std::string& deviceId);
    virtual ~DeviceBase() = default;

    std::string GetDeviceId()      const { return _deviceId; }
    std::string GetProtocolType()  const { return _protocolType; }

    virtual jivi::model::Device GetJiviModelDevice() const = 0;

    virtual std::vector<std::string> GetEndpointIds() const { return {}; }

    // Endpoint 메타 편집. endpoint 개념이 없는 프로토콜은 기본 INVALID_REQUEST.
    virtual core::ResultCode SetEndpointName(const std::string& /*endpointId*/, const std::string& /*name*/)
    { return core::INVALID_REQUEST; }
    virtual core::ResultCode SetEndpointLocation(const std::string& /*endpointId*/, uint64_t /*locationId*/)
    { return core::INVALID_REQUEST; }

    core::ResultCode SetDeviceName(const std::string& deviceName);
    core::ResultCode GetDeviceName(std::string& deviceName) const;
    void EmitNameChanged(const std::string& deviceName);

    bool IsOnline() const { return _online; }
    void SetOnline(bool online);

    uint64_t GetLocationId() const { return _locationId; }
    void ResetLocation();
    core::ResultCode SetLocation(uint64_t locationId);

protected:
    std::string _deviceId;
    std::string _protocolType;
    std::string _deviceName;
    uint64_t    _locationId = 0;
    bool        _online = false;
};
