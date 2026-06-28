#define OBX_CPP_FILE
#include "database/DeviceDAO.h"

#include <set>

DeviceDAO::DeviceDAO() : _store(nullptr) {
    Initialize("build/devicemanager-obx");
    _locationBox.emplace(GetStore());
    _deviceBox.emplace(GetStore());
    _endpointBox.emplace(GetStore());
    _exposeBox.emplace(GetStore());
    _deviceLocaleInfoBox.emplace(GetStore());
    _exposeLocaleInfoBox.emplace(GetStore());
    _exposePriorityInfoBox.emplace(GetStore());
}

DeviceDAO::~DeviceDAO() {
    // Store는 소멸자에서 자동으로 정리됨
    _store.reset();
}

DeviceDAO& DeviceDAO::GetInstance() {
    static DeviceDAO instance;
    return instance;
}

void DeviceDAO::Initialize(const std::string& dbPath) {
    if (_store) {
        return; // 이미 초기화됨
    }

    OBX_model* model = nullptr;
    try {
        model = create_obx_model();
        if (!model) {
            ERROR("Failed to create ObjectBox model");
            return;
        }

        // 모델 에러 체크
        obx_err errorCode = obx_model_error_code(model);
        if (errorCode != OBX_SUCCESS) {
            const char* errorMsg = obx_model_error_message(model);
            ERROR("ObjectBox model error: %s (code: %d)", errorMsg ? errorMsg : "unknown", errorCode);
            obx_model_free(model);
            return;
        }

        obx::Options options;
        options.model(model); // Store가 모델의 소유권을 가져감
        options.directory(dbPath);

        _store = std::make_unique<obx::Store>(options);
        LOG("ObjectBox database initialized at path: %s", dbPath.c_str());
    } catch (const obx::Exception& e) {
        ERROR("Failed to open ObjectBox database: %s", e.what());
        // 예외 발생 시 모델이 Store에 전달되지 않았으면 수동으로 해제
        if (model) {
            obx_model_free(model);
        }
        _store.reset();
        throw;
    } catch (const std::exception& e) {
        ERROR("Unexpected error during database initialization: %s", e.what());
        if (model) {
            obx_model_free(model);
        }
        _store.reset();
        throw;
    }
}

obx::Store& DeviceDAO::GetStore() {
    if (!_store) {
        ERROR("ObjectBox store is not initialized!");
        throw std::runtime_error("ObjectBox store is not initialized");
    }
    return *_store;
}

bool DeviceDAO::IsInitialized() const {
    return _store != nullptr;
}

// ===================== Device base 스냅샷 =====================

void DeviceDAO::UpsertDeviceSnapshot(const devicedb::DeviceSnapshot& snap) {
    if (!_deviceBox.has_value() || !_exposeBox.has_value() || !_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    try {
        obx::Transaction tx = GetStore().txWrite();

        // 1) Device base upsert. deviceName/locationId/registrationState는 보존(신규일 때만 초기화).
        auto existing = GetDeviceByDeviceId(snap.deviceId);
        Device dev;
        if (existing.has_value()) {
            dev = existing.value();
        } else {
            dev.id = 0;
            dev.deviceId = snap.deviceId;
            dev.deviceName = snap.deviceId;
            dev.locationId = 0;
            dev.registrationState = snap.registrationState.empty() ? "interviewing" : snap.registrationState;
        }
        dev.protocolType = snap.protocolType;
        dev.type = snap.type;
        dev.model = snap.model;
        dev.vendor = snap.vendor;
        dev.powerSource = snap.powerSource;
        dev.description = snap.description;
        dev.supportsOta = snap.supportsOta;
        _deviceBox->put(dev);

        // 2) expose row 전량 교체 (deviceId 기준 삭제 후 재삽입)
        _exposeBox->query(DeviceExpose_::deviceId.equals(snap.deviceId)).build().remove();
        if (!snap.exposes.empty()) {
            std::vector<DeviceExpose> rows;
            rows.reserve(snap.exposes.size());
            for (const auto& e : snap.exposes) {
                DeviceExpose r;
                r.id = 0;
                r.deviceId = snap.deviceId;
                r.endpointId = e.endpointId;
                r.property = e.property;
                r.exposeType = e.exposeType;
                r.label = e.label;
                r.description = e.description;
                r.access = e.access;
                r.role = e.role;
                r.attributesJson = e.attributesJson;
                rows.push_back(std::move(r));
            }
            _exposeBox->put(rows);
        }

        // 3) endpoint row는 name/location 보존이 핵심이므로 없을 때만 생성.
        for (const auto& epId : snap.endpointIds) {
            if (!GetEndpointByDeviceIdAndEndpointId(snap.deviceId, epId).has_value()) {
                Endpoint ep;
                ep.id = 0;
                ep.deviceId = snap.deviceId;
                ep.endpointId = epId;
                ep.endpointName = epId;
                ep.locationId = 0;
                _endpointBox->put(ep);
            }
        }

        tx.success();
    } catch (const obx::Exception& e) {
        ERROR("Failed to upsert device snapshot %s: %s", snap.deviceId.c_str(), e.what());
        throw;
    }
}

std::vector<devicedb::DeviceSnapshot> DeviceDAO::ReadAllDeviceSnapshots() {
    if (!_deviceBox.has_value() || !_exposeBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    std::vector<devicedb::DeviceSnapshot> result;
    try {
        auto devices = _deviceBox->getAll();
        result.reserve(devices.size());
        for (const auto& d : devices) {
            devicedb::DeviceSnapshot s;
            s.deviceId = d->deviceId;
            s.protocolType = d->protocolType;
            s.type = d->type;
            s.model = d->model;
            s.vendor = d->vendor;
            s.powerSource = d->powerSource;
            s.description = d->description;
            s.supportsOta = d->supportsOta;
            s.registrationState = d->registrationState;
            s.deviceName = d->deviceName;
            s.locationId = d->locationId;

            auto exposes = _exposeBox->query(DeviceExpose_::deviceId.equals(d->deviceId)).build().find();
            std::set<std::string> epSet;
            s.exposes.reserve(exposes.size());
            for (const auto& e : exposes) {
                devicedb::ExposeRow r;
                r.endpointId = e.endpointId;
                r.property = e.property;
                r.exposeType = e.exposeType;
                r.label = e.label;
                r.description = e.description;
                r.role = e.role;
                r.access = e.access;
                r.attributesJson = e.attributesJson;
                s.exposes.push_back(std::move(r));
                if (!e.endpointId.empty()) epSet.insert(e.endpointId);
            }
            s.endpointIds.assign(epSet.begin(), epSet.end());

            result.push_back(std::move(s));
        }
        LOG("Read %zu device snapshots from database", result.size());
    } catch (const obx::Exception& e) {
        ERROR("Failed to read device snapshots: %s", e.what());
        throw;
    }
    return result;
}

void DeviceDAO::SetRegistrationState(const std::string& deviceId, const std::string& state) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }
    try {
        auto existing = GetDeviceByDeviceId(deviceId);
        Device dev;
        if (existing.has_value()) {
            dev = existing.value();
        } else {
            dev.id = 0;
            dev.deviceId = deviceId;
            dev.deviceName = deviceId;
            dev.locationId = 0;
        }
        dev.registrationState = state;
        _deviceBox->put(dev);
    } catch (const obx::Exception& e) {
        ERROR("Failed to set registration state %s -> %s: %s", deviceId.c_str(), state.c_str(), e.what());
        throw;
    }
}

std::optional<std::string> DeviceDAO::GetRegistrationState(const std::string& deviceId) {
    auto d = GetDeviceByDeviceId(deviceId);
    if (d.has_value() && !d->registrationState.empty()) {
        return d->registrationState;
    }
    return std::nullopt;
}

// ===================== Device 이름/위치 =====================

void DeviceDAO::InsertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    try {
        auto existingDevice = GetDeviceByDeviceId(deviceId);

        Device device;
        if (existingDevice.has_value()) {
            device = existingDevice.value();
            device.deviceName = deviceName;
            _deviceBox->put(device);
            LOG("Updated device: %s -> %s", deviceId.c_str(), deviceName.c_str());
        } else {
            device.id = 0; // ObjectBox가 자동으로 할당
            device.deviceId = deviceId;
            device.deviceName = deviceName;
            device.locationId = 0;
            device.registrationState = "interviewing";
            _deviceBox->put(device);
            LOG("Inserted device: %s -> %s", deviceId.c_str(), deviceName.c_str());
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to insert/update device %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

std::map<std::string, std::string> DeviceDAO::ReadAllDevicesIdName() {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    std::map<std::string, std::string> devices;

    try {
        auto allDevices = _deviceBox->getAll();
        for (const auto& device : allDevices) {
            devices[device->deviceId] = device->deviceName;
        }
        LOG("Read %zu devices from database", devices.size());
    } catch (const obx::Exception& e) {
        ERROR("Failed to read all devices: %s", e.what());
        throw;
    }

    return devices;
}

void DeviceDAO::DeleteDevice(const std::string& deviceId) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    try {
        auto query = _deviceBox->query(Device_::deviceId.equals(deviceId)).build();
        uint64_t removedCount = query.remove();
        if (removedCount > 0) {
            LOG("Deleted %llu device(s) with deviceId: %s",
                static_cast<unsigned long long>(removedCount), deviceId.c_str());
        } else {
            LOG("Device not found for deletion: %s", deviceId.c_str());
        }

        // 해당 device의 expose row 삭제
        if (_exposeBox.has_value()) {
            auto exposeQuery = _exposeBox->query(DeviceExpose_::deviceId.equals(deviceId)).build();
            uint64_t removedExposes = exposeQuery.remove();
            if (removedExposes > 0) {
                LOG("Deleted %llu expose row(s) for deviceId: %s",
                    static_cast<unsigned long long>(removedExposes), deviceId.c_str());
            }
        }

        // 해당 device의 모든 endpoint도 삭제
        if (_endpointBox.has_value()) {
            auto endpointQuery = _endpointBox->query(Endpoint_::deviceId.equals(deviceId)).build();
            uint64_t endpointRemovedCount = endpointQuery.remove();
            if (endpointRemovedCount > 0) {
                LOG("Deleted %llu endpoint(s) for deviceId: %s",
                    static_cast<unsigned long long>(endpointRemovedCount), deviceId.c_str());
            }
        }

        if (_deviceLocaleInfoBox.has_value()) {
            auto deviceLocalizedQuery = _deviceLocaleInfoBox->query(DeviceLocaleInfo_::deviceId.equals(deviceId)).build();
            uint64_t removedLocalizedDevices = deviceLocalizedQuery.remove();
            if (removedLocalizedDevices > 0) {
                LOG("Deleted %llu localized device row(s) for deviceId: %s",
                    static_cast<unsigned long long>(removedLocalizedDevices), deviceId.c_str());
            }
        }

        if (_exposeLocaleInfoBox.has_value()) {
            auto exposeLocalizedQuery = _exposeLocaleInfoBox->query(ExposeLocaleInfo_::deviceId.equals(deviceId)).build();
            uint64_t removedLocalizedExposes = exposeLocalizedQuery.remove();
            if (removedLocalizedExposes > 0) {
                LOG("Deleted %llu localized expose row(s) for deviceId: %s",
                    static_cast<unsigned long long>(removedLocalizedExposes), deviceId.c_str());
            }
        }

        if (_exposePriorityInfoBox.has_value()) {
            auto exposePriorityQuery = _exposePriorityInfoBox->query(ExposePriorityInfo_::deviceId.equals(deviceId)).build();
            uint64_t removedPriorities = exposePriorityQuery.remove();
            if (removedPriorities > 0) {
                LOG("Deleted %llu expose priority row(s) for deviceId: %s",
                    static_cast<unsigned long long>(removedPriorities), deviceId.c_str());
            }
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to delete device %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

std::optional<Device> DeviceDAO::GetDeviceByDeviceId(const std::string& deviceId) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    try {
        auto query = _deviceBox->query(Device_::deviceId.equals(deviceId)).build();
        auto results = query.find();
        if (!results.empty()) {
            return results[0];
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get device %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::SetDeviceLocationId(const std::string& deviceId, uint64_t locationId) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }
    try {
        auto existingDevice = GetDeviceByDeviceId(deviceId);
        if (!existingDevice.has_value()) {
            LOG("SetDeviceLocationId: device not found: %s", deviceId.c_str());
            return;
        }
        Device device = existingDevice.value();
        device.locationId = locationId;
        _deviceBox->put(device);
        LOG("Set device location: %s -> locationId %llu", deviceId.c_str(), static_cast<unsigned long long>(locationId));
    } catch (const obx::Exception& e) {
        ERROR("Failed to set device location %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

// ===================== per-locale device description =====================

std::optional<std::string> DeviceDAO::GetDeviceLocaleDescription(const std::string& deviceId, const std::string& locale) {
    if (!_deviceLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO deviceLocaleInfoBox is not initialized");
    }
    try {
        auto query = _deviceLocaleInfoBox->query(
            DeviceLocaleInfo_::deviceId.equals(deviceId) && DeviceLocaleInfo_::locale.equals(locale)
        ).build();
        auto results = query.find();
        if (!results.empty() && !results[0].description.empty()) {
            return results[0].description;
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get localized device description %s/%s: %s", deviceId.c_str(), locale.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::UpsertDeviceLocaleInfo(const std::string& deviceId,
                                       const std::string& locale,
                                       const std::string& description) {
    if (!_deviceLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO deviceLocaleInfoBox is not initialized");
    }

    try {
        auto query = _deviceLocaleInfoBox->query(
            DeviceLocaleInfo_::deviceId.equals(deviceId) && DeviceLocaleInfo_::locale.equals(locale)
        ).build();
        auto results = query.find();

        DeviceLocaleInfo row;
        if (!results.empty()) {
            row = results[0];
        } else {
            row.id = 0;
            row.deviceId = deviceId;
            row.locale = locale;
        }
        row.description = description;
        _deviceLocaleInfoBox->put(row);
    } catch (const obx::Exception& e) {
        ERROR("Failed to upsert localized device info %s/%s: %s", deviceId.c_str(), locale.c_str(), e.what());
        throw;
    }
}

// ===================== Location CRUD =====================

std::vector<jivi::model::LocationInfo> DeviceDAO::GetLocationList() {
    if (!_locationBox.has_value()) {
        throw std::runtime_error("DeviceDAO locationBox is not initialized");
    }
    std::vector<jivi::model::LocationInfo> result;
    try {
        auto all = _locationBox->getAll();
        result.reserve(all.size());
        for (const auto& loc : all) {
            result.push_back({loc->id, loc->value});
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to get location list: %s", e.what());
        throw;
    }
    return result;
}

std::pair<uint64_t, bool> DeviceDAO::CreateLocation(const std::string& value) {
    if (!_locationBox.has_value()) {
        throw std::runtime_error("DeviceDAO locationBox is not initialized");
    }
    try {
        auto dupQuery = _locationBox->query(Location_::value.equals(value)).build();
        auto dupResults = dupQuery.find();
        if (!dupResults.empty()) {
            WARN("Location already exists: id=%llu value=%s",
                 static_cast<unsigned long long>(dupResults[0].id), value.c_str());
            return {static_cast<uint64_t>(dupResults[0].id), false};
        }
        Location loc;
        loc.id = 0;
        loc.value = value;
        obx_id id = _locationBox->put(loc);
        LOG("Created location: id=%llu value=%s", static_cast<unsigned long long>(id), value.c_str());
        return {static_cast<uint64_t>(id), true};
    } catch (const obx::Exception& e) {
        ERROR("Failed to create location: %s", e.what());
        throw;
    }
}

core::ResultCode DeviceDAO::UpdateLocation(uint64_t locationId, const std::string& value) {
    if (!_locationBox.has_value()) {
        throw std::runtime_error("DeviceDAO locationBox is not initialized");
    }
    try {
        auto loc = _locationBox->get(locationId);
        if (!loc) {
            return core::ResultCode::NOT_FOUND;
        }
        auto dupQuery = _locationBox->query(Location_::value.equals(value)).build();
        auto dupResults = dupQuery.find();
        for (const auto& dup : dupResults) {
            if (static_cast<uint64_t>(dup.id) != locationId) {
                WARN("Location with same value already exists: id=%llu value=%s",
                     static_cast<unsigned long long>(dup.id), value.c_str());
                return core::ResultCode::ALREADY_EXISTS;
            }
        }
        loc->value = value;
        _locationBox->put(*loc);
        LOG("Updated location: id=%llu value=%s", static_cast<unsigned long long>(locationId), value.c_str());
        return core::ResultCode::SUCCESS;
    } catch (const obx::Exception& e) {
        ERROR("Failed to update location %llu: %s", static_cast<unsigned long long>(locationId), e.what());
        throw;
    }
}

bool DeviceDAO::DeleteLocation(uint64_t locationId) {
    if (!_locationBox.has_value()) {
        throw std::runtime_error("DeviceDAO locationBox is not initialized");
    }
    try {
        auto query = _locationBox->query(Location_::id.equals(locationId)).build();
        uint64_t removedCount = query.remove();
        if (removedCount > 0) {
            LOG("Deleted location: id=%llu", static_cast<unsigned long long>(locationId));
            return true;
        }
        return false;
    } catch (const obx::Exception& e) {
        ERROR("Failed to delete location %llu: %s", static_cast<unsigned long long>(locationId), e.what());
        throw;
    }
}

std::optional<std::string> DeviceDAO::GetLocationById(uint64_t locationId) {
    if (!_locationBox.has_value()) {
        throw std::runtime_error("DeviceDAO locationBox is not initialized");
    }
    if (locationId == 0) {
        return std::nullopt;
    }
    try {
        auto loc = _locationBox->get(locationId);
        if (loc) {
            return loc->value;
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get location %llu: %s", static_cast<unsigned long long>(locationId), e.what());
        throw;
    }
}

// ===================== Endpoint 이름/위치 =====================

std::map<std::pair<std::string, std::string>, std::string> DeviceDAO::ReadAllEndpointsIdName() {
    if (!_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointBox is not initialized");
    }

    std::map<std::pair<std::string, std::string>, std::string> endpoints;

    try {
        auto allEndpoints = _endpointBox->getAll();
        for (const auto& endpoint : allEndpoints) {
            endpoints[std::make_pair(endpoint->deviceId, endpoint->endpointId)] = endpoint->endpointName;
        }
        LOG("Read %zu endpoints from database", endpoints.size());
    } catch (const obx::Exception& e) {
        ERROR("Failed to read all endpoints: %s", e.what());
        throw;
    }

    return endpoints;
}

void DeviceDAO::InsertOrUpdateEndpointIdName(const std::string& deviceId, const std::string& endpointId, const std::string& endpointName) {
    if (!_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointBox is not initialized");
    }

    try {
        auto existingEndpoint = GetEndpointByDeviceIdAndEndpointId(deviceId, endpointId);

        Endpoint endpoint;
        if (existingEndpoint.has_value()) {
            endpoint = existingEndpoint.value();
            endpoint.endpointName = endpointName;
            _endpointBox->put(endpoint);
            LOG("Updated endpoint: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), endpointName.c_str());
        } else {
            endpoint.id = 0;
            endpoint.deviceId = deviceId;
            endpoint.endpointId = endpointId;
            endpoint.endpointName = endpointName;
            endpoint.locationId = 0;
            _endpointBox->put(endpoint);
            LOG("Inserted endpoint: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), endpointName.c_str());
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to insert/update endpoint %s/%s: %s", deviceId.c_str(), endpointId.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::SetEndpointLocationId(const std::string& deviceId, const std::string& endpointId, uint64_t locationId) {
    if (!_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointBox is not initialized");
    }
    try {
        auto existing = GetEndpointByDeviceIdAndEndpointId(deviceId, endpointId);
        Endpoint endpoint;
        if (existing.has_value()) {
            endpoint = existing.value();
        } else {
            endpoint.id = 0;
            endpoint.deviceId = deviceId;
            endpoint.endpointId = endpointId;
            endpoint.endpointName = endpointId;
        }
        endpoint.locationId = locationId;
        _endpointBox->put(endpoint);
        LOG("Set endpoint location: %s/%s -> locationId %llu",
            deviceId.c_str(), endpointId.c_str(), static_cast<unsigned long long>(locationId));
    } catch (const obx::Exception& e) {
        ERROR("Failed to set endpoint location %s/%s: %s", deviceId.c_str(), endpointId.c_str(), e.what());
        throw;
    }
}

std::optional<Endpoint> DeviceDAO::GetEndpointByDeviceIdAndEndpointId(const std::string& deviceId, const std::string& endpointId) {
    if (!_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointBox is not initialized");
    }

    try {
        auto query = _endpointBox->query(
            Endpoint_::deviceId.equals(deviceId) && Endpoint_::endpointId.equals(endpointId)
        ).build();
        auto results = query.find();
        if (!results.empty()) {
            return results[0];
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get endpoint %s/%s: %s", deviceId.c_str(), endpointId.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::DeleteEndpoint(const std::string& deviceId, const std::string& endpointId) {
    if (!_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointBox is not initialized");
    }

    try {
        auto query = _endpointBox->query(
            Endpoint_::deviceId.equals(deviceId) && Endpoint_::endpointId.equals(endpointId)
        ).build();
        uint64_t removedCount = query.remove();
        if (removedCount > 0) {
            LOG("Deleted %llu endpoint(s) with deviceId: %s, endpointId: %s",
                static_cast<unsigned long long>(removedCount), deviceId.c_str(), endpointId.c_str());
        } else {
            LOG("Endpoint not found for deletion: %s/%s", deviceId.c_str(), endpointId.c_str());
        }

        if (_exposeLocaleInfoBox.has_value()) {
            auto exposeLocalizedQuery = _exposeLocaleInfoBox->query(
                ExposeLocaleInfo_::deviceId.equals(deviceId) &&
                ExposeLocaleInfo_::endpointId.equals(endpointId)
            ).build();
            uint64_t removedLocalizedExposes = exposeLocalizedQuery.remove();
            if (removedLocalizedExposes > 0) {
                LOG("Deleted %llu localized expose row(s) with deviceId: %s, endpointId: %s",
                    static_cast<unsigned long long>(removedLocalizedExposes), deviceId.c_str(), endpointId.c_str());
            }
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to delete endpoint %s/%s: %s", deviceId.c_str(), endpointId.c_str(), e.what());
        throw;
    }
}

// ===================== per-locale expose label/description =====================

void DeviceDAO::UpsertExposeLocaleInfo(const std::string& deviceId,
                                       const std::string& endpointId,
                                       const std::string& property,
                                       const std::string& locale,
                                       const std::string& label,
                                       const std::string& description) {
    if (!_exposeLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO exposeLocaleInfoBox is not initialized");
    }

    try {
        auto query = _exposeLocaleInfoBox->query(
            ExposeLocaleInfo_::deviceId.equals(deviceId) &&
            ExposeLocaleInfo_::endpointId.equals(endpointId) &&
            ExposeLocaleInfo_::property.equals(property) &&
            ExposeLocaleInfo_::locale.equals(locale)
        ).build();
        auto results = query.find();

        ExposeLocaleInfo row;
        if (!results.empty()) {
            row = results[0];
        } else {
            row.id = 0;
            row.deviceId = deviceId;
            row.endpointId = endpointId;
            row.property = property;
            row.locale = locale;
        }
        row.label = label;
        row.description = description;
        _exposeLocaleInfoBox->put(row);
    } catch (const obx::Exception& e) {
        ERROR("Failed to upsert localized expose info %s/%s/%s/%s: %s",
              deviceId.c_str(), endpointId.c_str(), property.c_str(), locale.c_str(), e.what());
        throw;
    }
}

std::map<std::string, std::pair<std::string, std::string>>
DeviceDAO::GetExposeLocaleMap(const std::string& deviceId, const std::string& locale) {
    std::map<std::string, std::pair<std::string, std::string>> result;
    if (!_exposeLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO exposeLocaleInfoBox is not initialized");
    }
    try {
        auto rows = _exposeLocaleInfoBox->query(
            ExposeLocaleInfo_::deviceId.equals(deviceId) &&
            ExposeLocaleInfo_::locale.equals(locale)
        ).build().find();
        for (const auto& r : rows) {
            std::string key = r.endpointId + std::string(1, '\x1f') + r.property;
            result[key] = {r.label, r.description};
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to get expose locale map %s/%s: %s", deviceId.c_str(), locale.c_str(), e.what());
        throw;
    }
    return result;
}

void DeviceDAO::UpsertExposePriorityInfo(const std::string& deviceId,
                                         const std::string& endpointId,
                                         const std::string& property,
                                         int32_t priority) {
    if (!_exposePriorityInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO exposePriorityInfoBox is not initialized");
    }

    try {
        auto query = _exposePriorityInfoBox->query(
            ExposePriorityInfo_::deviceId.equals(deviceId) &&
            ExposePriorityInfo_::endpointId.equals(endpointId) &&
            ExposePriorityInfo_::property.equals(property)
        ).build();
        auto results = query.find();

        ExposePriorityInfo row;
        if (!results.empty()) {
            row = results[0];
        } else {
            row.id = 0;
            row.deviceId = deviceId;
            row.endpointId = endpointId;
            row.property = property;
        }
        row.priority = priority;
        _exposePriorityInfoBox->put(row);
    } catch (const obx::Exception& e) {
        ERROR("Failed to upsert expose priority %s/%s/%s: %s",
              deviceId.c_str(), endpointId.c_str(), property.c_str(), e.what());
        throw;
    }
}

std::map<std::string, int32_t> DeviceDAO::GetExposePriorityMap(const std::string& deviceId) {
    std::map<std::string, int32_t> result;
    if (!_exposePriorityInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO exposePriorityInfoBox is not initialized");
    }
    try {
        auto rows = _exposePriorityInfoBox->query(
            ExposePriorityInfo_::deviceId.equals(deviceId)
        ).build().find();
        for (const auto& r : rows) {
            std::string key = r.endpointId + std::string(1, '\x1f') + r.property;
            result[key] = r.priority;
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to get expose priority map %s: %s", deviceId.c_str(), e.what());
        throw;
    }
    return result;
}
