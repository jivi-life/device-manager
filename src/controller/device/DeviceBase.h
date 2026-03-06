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
#include "shared_core/common/result_code.h"
#include "shared_core/common/client/devicemanager/dm_types.h"

#define DEVICE_DBUS_PATH_PREFIX "/com/jivi/DeviceManager/Device/"

using DeviceInfoDBus = sdbus::Struct<
    std::string,               // protocolType
    std::string,               // deviceId
    std::string,               // name
    std::string,               // type
    std::string,               // description
    std::string,               // model
    std::string,               // vendor
    std::string,               // powerSource
    bool,                      // interviewCompleted
    bool,                      // interviewing
    bool,                      // supportsOta
    bool,                      // online
    std::vector<std::string>,  // endpointIds
    uint64_t                   // locationId (0 = 미설정)
>;

class DeviceBase : public sdbus::AdaptorInterfaces<com::jivi::DeviceManager::Device_adaptor> {
public:
    DeviceBase(sdbus::IConnection& connection, const std::string& deviceId);
    virtual ~DeviceBase();

    std::string GetDeviceId() const {
        return _deviceId;
    }
    std::string GetProtocolType() const {
        return _protocolType;
    }
    std::string GetDbusObjectPath() const {
        return _dbusObjectPath;
    }

    virtual dm_client::DeviceInfo GetDeviceInfoStruct() const = 0;

    virtual std::map<std::string, std::string> GetEndpointIdPathMap() const {
        return {};
    }

    core::ResultCode SetDeviceName(const std::string& deviceName);
    core::ResultCode GetDeviceName(std::string& deviceName) const;
    void EmitNameChanged(const std::string& deviceName);
    bool IsOnline() const { return _online; }
    void SetOnline(bool online);

    uint64_t GetLocationId() const { return _locationId; }
    void ResetLocation();

protected:
    DeviceInfoDBus GetInfo() override;
    std::map<std::string, std::string> GetEndpointIdPathList() override;
    int32_t SetName(const std::string& deviceName) override;
    std::tuple<std::string, int32_t> GetName() override;
    std::tuple<uint64_t, int32_t> GetLocation() override;
    int32_t SetLocation(const uint64_t& locationId) override;

protected:
    std::string _deviceId;       // 고정값. 디바이스 고유 식별자.
    std::string _protocolType;   // 고정값. "Zigbee", "Matter" 둘 중 하나.
    std::string _deviceName;     // 사용자가 설정한 디바이스 이름
    uint64_t _locationId = 0;    // 0 = 미설정, Location 테이블 id 참조
    bool _online = false;
    std::string _dbusObjectPath;
};
