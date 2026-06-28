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
#include <utility>
#include <cstdint>
#include "jivi_core/common/util/log.h"
#include "jivi_core/common/model/devicemanager/Device.h"
#include "jivi_core/common/result_code.h"
#include "database/DeviceSnapshot.h"

/** ObjectBox 기반 Device 전체 스냅샷 + 다국어(locale) 메타데이터 저장. jivi jivi_core 모델 사용. */
class DeviceDAO {
public:
    static DeviceDAO& GetInstance();

    // === Device base 스냅샷 ===
    // base 정적 정보(type/model/vendor/exposes 등)를 원자적으로 upsert.
    // deviceName/locationId/registrationState 는 보존(신규일 때만 초기화)한다.
    void UpsertDeviceSnapshot(const devicedb::DeviceSnapshot& snap);
    // 모든 device의 base 스냅샷(exposes 포함) 읽기. RestoreBackup용.
    std::vector<devicedb::DeviceSnapshot> ReadAllDeviceSnapshots();

    // === registrationState (스냅샷 upsert와 분리: in-memory 최신 상태를 덮어쓰지 않도록) ===
    void SetRegistrationState(const std::string& deviceId, const std::string& state);
    std::optional<std::string> GetRegistrationState(const std::string& deviceId);

    // === Device 이름/위치 (사용자 데이터) ===
    std::map<std::string, std::string> ReadAllDevicesIdName();
    void InsertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName);
    void DeleteDevice(const std::string& deviceId);
    std::optional<Device> GetDeviceByDeviceId(const std::string& deviceId);
    void SetDeviceLocationId(const std::string& deviceId, uint64_t locationId);

    // === per-locale device description overlay (write: Insight, read: GetJiviModelDevice) ===
    void UpsertDeviceLocaleInfo(const std::string& deviceId,
                                const std::string& locale,
                                const std::string& description);
    std::optional<std::string> GetDeviceLocaleDescription(const std::string& deviceId,
                                                          const std::string& locale);

    // === Location CRUD ===
    std::vector<jivi::model::LocationInfo> GetLocationList();
    std::pair<uint64_t, bool> CreateLocation(const std::string& value);
    core::ResultCode UpdateLocation(uint64_t locationId, const std::string& value);
    bool DeleteLocation(uint64_t locationId);
    std::optional<std::string> GetLocationById(uint64_t locationId);

    // === Endpoint 이름/위치 (사용자 데이터) ===
    std::map<std::pair<std::string, std::string>, std::string> ReadAllEndpointsIdName();
    void InsertOrUpdateEndpointIdName(const std::string& deviceId, const std::string& endpointId, const std::string& endpointName);
    std::optional<Endpoint> GetEndpointByDeviceIdAndEndpointId(const std::string& deviceId, const std::string& endpointId);
    void SetEndpointLocationId(const std::string& deviceId, const std::string& endpointId, uint64_t locationId);
    void DeleteEndpoint(const std::string& deviceId, const std::string& endpointId);

    // === per-locale expose label/description overlay ===
    void UpsertExposeLocaleInfo(const std::string& deviceId,
                                const std::string& endpointId,
                                const std::string& property,
                                const std::string& locale,
                                const std::string& label,
                                const std::string& description);
    // device 전체의 expose locale overlay를 1회 조회해 map으로 반환(per-request N+1 회피).
    // key = endpointId + "\x1f" + property, value = {label, description}
    std::map<std::string, std::pair<std::string, std::string>>
        GetExposeLocaleMap(const std::string& deviceId, const std::string& locale);

    // === per-expose priority overlay (write: Insight 2차, read: GetJiviModelDevice) ===
    void UpsertExposePriorityInfo(const std::string& deviceId,
                                  const std::string& endpointId,
                                  const std::string& property,
                                  int32_t priority);
    // device 전체의 expose priority overlay를 1회 조회해 map으로 반환(per-request N+1 회피).
    // key = endpointId + "\x1f" + property, value = priority
    std::map<std::string, int32_t> GetExposePriorityMap(const std::string& deviceId);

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
    std::optional<obx::Box<Device>> _deviceBox;
    std::optional<obx::Box<Endpoint>> _endpointBox;
    std::optional<obx::Box<DeviceExpose>> _exposeBox;
    std::optional<obx::Box<DeviceLocaleInfo>> _deviceLocaleInfoBox;
    std::optional<obx::Box<ExposeLocaleInfo>> _exposeLocaleInfoBox;
    std::optional<obx::Box<ExposePriorityInfo>> _exposePriorityInfoBox;
};
