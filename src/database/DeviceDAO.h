#pragma once

#include "jivi_core/objectbox/devicemanager/DeviceManager.obx.hpp"
#include "jivi_core/objectbox/devicemanager/objectbox-model.h"
#include <objectbox.hpp>

#include <string>
#include <map>
#include <optional>
#include <memory>
#include <stdexcept>
#include <vector>
#include <cstdint>
#include "jivi_core/common/util/log.h"
#include "jivi_core/common/model/devicemanager/Device.h"
#include "jivi_core/common/result_code.h"

/** ObjectBox 기반 Device/Endpoint 메타데이터(이름 등) 저장. jivi jivi_core 모델 사용. */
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
    // Set device location (0 = clear)
    void SetDeviceLocationId(const std::string& deviceId, uint64_t locationId);
    // Get locale-specific device metadata by deviceId + locale
    std::optional<DeviceLocaleInfo> GetDeviceLocaleInfo(const std::string& deviceId, const std::string& locale);
    // Insert or update locale-specific device metadata
    void UpsertDeviceLocaleInfo(const std::string& deviceId,
                                const std::string& locale,
                                const std::string& type,
                                const std::string& description,
                                const std::string& vendor,
                                const std::string& powerSource);

    // Location CRUD
    std::vector<jivi::model::LocationInfo> GetLocationList();
    std::pair<uint64_t, bool> CreateLocation(const std::string& value);
    core::ResultCode UpdateLocation(uint64_t locationId, const std::string& value);
    bool DeleteLocation(uint64_t locationId);
    std::optional<std::string> GetLocationById(uint64_t locationId);

    // Get All EndpointId, EndpointName
    std::map<std::pair<std::string, std::string>, std::string> ReadAllEndpointsIdName();
    // Insert or Update EndpointId, EndpointName
    void InsertOrUpdateEndpointIdName(const std::string& deviceId, const std::string& endpointId, const std::string& endpointName);
    // Get Endpoint by deviceId and endpointId
    std::optional<EndpointIdName> GetEndpointByDeviceIdAndEndpointId(const std::string& deviceId, const std::string& endpointId);
    // Set endpoint location (0 = inherit device location)
    void SetEndpointLocationId(const std::string& deviceId, const std::string& endpointId, uint64_t locationId);
    // Delete Endpoint by deviceId and endpointId
    void DeleteEndpoint(const std::string& deviceId, const std::string& endpointId);
    // Get locale-specific endpoint metadata by deviceId + endpointId + locale
    std::optional<EndpointLocaleInfo> GetEndpointLocaleInfo(const std::string& deviceId, const std::string& endpointId, const std::string& locale);
    // Insert or update locale-specific endpoint metadata
    void UpsertEndpointLocaleInfo(const std::string& deviceId,
                                  const std::string& endpointId,
                                  const std::string& locale,
                                  const std::string& name);
    // Get locale-specific expose metadata by deviceId + endpointId + property + locale
    std::optional<ExposeLocaleInfo> GetExposeLocaleInfo(const std::string& deviceId,
                                                        const std::string& endpointId,
                                                        const std::string& property,
                                                        const std::string& locale);
    // Insert or update locale-specific expose metadata
    void UpsertExposeLocaleInfo(const std::string& deviceId,
                                const std::string& endpointId,
                                const std::string& property,
                                const std::string& locale,
                                const std::string& label,
                                const std::string& description);

    bool IsInitialized() const;

private:
    DeviceDAO();
    ~DeviceDAO();

    DeviceDAO(const DeviceDAO&) = delete;
    DeviceDAO& operator=(const DeviceDAO&) = delete;

    void Initialize(const std::string& dbPath);
    obx::Store& GetStore();

    std::unique_ptr<obx::Store> _store;
    std::optional<obx::Box<Location>> _locationBox;
    std::optional<obx::Box<DeviceIdName>> _deviceBox;
    std::optional<obx::Box<EndpointIdName>> _endpointBox;
    std::optional<obx::Box<DeviceLocaleInfo>> _deviceLocaleInfoBox;
    std::optional<obx::Box<EndpointLocaleInfo>> _endpointLocaleInfoBox;
    std::optional<obx::Box<ExposeLocaleInfo>> _exposeLocaleInfoBox;
};
