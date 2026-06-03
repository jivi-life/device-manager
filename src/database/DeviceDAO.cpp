#define OBX_CPP_FILE
#include "database/DeviceDAO.h"

DeviceDAO::DeviceDAO() : _store(nullptr) {
    Initialize("build/devicemanager-obx");
    _locationBox.emplace(GetStore());
    _deviceBox.emplace(GetStore());
    _endpointBox.emplace(GetStore());
    _deviceLocaleInfoBox.emplace(GetStore());
    _endpointLocaleInfoBox.emplace(GetStore());
    _exposeLocaleInfoBox.emplace(GetStore());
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

void DeviceDAO::InsertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    try {
        // deviceId에 unique index가 있어서, 충돌 시 ObjectBox가 자동으로 처리
        // 기존 레코드가 있으면 업데이트, 없으면 삽입
        auto existingDevice = GetDeviceByDeviceId(deviceId);

        DeviceIdName device;
        if (existingDevice.has_value()) {
            // 기존 디바이스 업데이트
            device = existingDevice.value();
            device.deviceName = deviceName;
            _deviceBox->put(device);
            LOG("Updated device: %s -> %s", deviceId.c_str(), deviceName.c_str());
        } else {
            // 새 디바이스 삽입
            device.id = 0; // ObjectBox가 자동으로 할당
            device.deviceId = deviceId;
            device.deviceName = deviceName;
            device.locationId = 0;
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
        // getAll()은 unique_ptr의 벡터를 반환하며, nullptr은 반환하지 않음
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
        // Query를 사용하여 직접 삭제 (더 효율적)
        auto query = _deviceBox->query(DeviceIdName_::deviceId.equals(deviceId)).build();
        uint64_t removedCount = query.remove();

        if (removedCount > 0) {
            LOG("Deleted %llu device(s) with deviceId: %s",
                static_cast<unsigned long long>(removedCount), deviceId.c_str());
        } else {
            LOG("Device not found for deletion: %s", deviceId.c_str());
        }

        // 해당 device의 모든 endpoint도 삭제
        if (_endpointBox.has_value()) {
            auto endpointQuery = _endpointBox->query(EndpointIdName_::deviceId.equals(deviceId)).build();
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

        if (_endpointLocaleInfoBox.has_value()) {
            auto endpointLocalizedQuery = _endpointLocaleInfoBox->query(EndpointLocaleInfo_::deviceId.equals(deviceId)).build();
            uint64_t removedLocalizedEndpoints = endpointLocalizedQuery.remove();
            if (removedLocalizedEndpoints > 0) {
                LOG("Deleted %llu localized endpoint row(s) for deviceId: %s",
                    static_cast<unsigned long long>(removedLocalizedEndpoints), deviceId.c_str());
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
    } catch (const obx::Exception& e) {
        ERROR("Failed to delete device %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

std::optional<DeviceIdName> DeviceDAO::GetDeviceByDeviceId(const std::string& deviceId) {
    if (!_deviceBox.has_value()) {
        throw std::runtime_error("DeviceDAO box is not initialized");
    }

    try {
        auto query = _deviceBox->query(DeviceIdName_::deviceId.equals(deviceId)).build();
        auto results = query.find(); // std::vector<DeviceIdName> 반환

        if (!results.empty()) {
            return results[0]; // 값 복사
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
        DeviceIdName device = existingDevice.value();
        device.locationId = locationId;
        _deviceBox->put(device);
        LOG("Set device location: %s -> locationId %llu", deviceId.c_str(), static_cast<unsigned long long>(locationId));
    } catch (const obx::Exception& e) {
        ERROR("Failed to set device location %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

std::optional<DeviceLocaleInfo> DeviceDAO::GetDeviceLocaleInfo(const std::string& deviceId, const std::string& locale) {
    if (!_deviceLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO deviceLocalizedBox is not initialized");
    }

    try {
        auto query = _deviceLocaleInfoBox->query(
            DeviceLocaleInfo_::deviceId.equals(deviceId) && DeviceLocaleInfo_::locale.equals(locale)
        ).build();
        auto results = query.find();
        if (!results.empty()) {
            return results[0];
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get localized device info %s/%s: %s", deviceId.c_str(), locale.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::UpsertDeviceLocaleInfo(const std::string& deviceId,
                                       const std::string& locale,
                                       const std::string& type,
                                       const std::string& description,
                                       const std::string& vendor,
                                       const std::string& powerSource) {
    if (!_deviceLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO deviceLocalizedBox is not initialized");
    }

    try {
        auto existing = GetDeviceLocaleInfo(deviceId, locale);
        DeviceLocaleInfo row;
        if (existing.has_value()) {
            row = existing.value();
        } else {
            row.id = 0;
            row.deviceId = deviceId;
            row.locale = locale;
        }

        row.type = type;
        row.description = description;
        row.vendor = vendor;
        row.powerSource = powerSource;
        _deviceLocaleInfoBox->put(row);
    } catch (const obx::Exception& e) {
        ERROR("Failed to upsert localized device info %s/%s: %s", deviceId.c_str(), locale.c_str(), e.what());
        throw;
    }
}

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

        EndpointIdName endpoint;
        if (existingEndpoint.has_value()) {
            // 기존 endpoint 업데이트
            endpoint = existingEndpoint.value();
            endpoint.endpointName = endpointName;
            _endpointBox->put(endpoint);
            LOG("Updated endpoint: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), endpointName.c_str());
        } else {
            // 새 endpoint 삽입
            endpoint.id = 0; // ObjectBox가 자동으로 할당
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
        EndpointIdName endpoint;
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

std::optional<EndpointIdName> DeviceDAO::GetEndpointByDeviceIdAndEndpointId(const std::string& deviceId, const std::string& endpointId) {
    if (!_endpointBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointBox is not initialized");
    }

    try {
        auto query = _endpointBox->query(
            EndpointIdName_::deviceId.equals(deviceId) && EndpointIdName_::endpointId.equals(endpointId)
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
            EndpointIdName_::deviceId.equals(deviceId) && EndpointIdName_::endpointId.equals(endpointId)
        ).build();
        uint64_t removedCount = query.remove();

        if (removedCount > 0) {
            LOG("Deleted %llu endpoint(s) with deviceId: %s, endpointId: %s",
                static_cast<unsigned long long>(removedCount), deviceId.c_str(), endpointId.c_str());
        } else {
            LOG("Endpoint not found for deletion: %s/%s", deviceId.c_str(), endpointId.c_str());
        }

        if (_endpointLocaleInfoBox.has_value()) {
            auto endpointLocalizedQuery = _endpointLocaleInfoBox->query(
                EndpointLocaleInfo_::deviceId.equals(deviceId) &&
                EndpointLocaleInfo_::endpointId.equals(endpointId)
            ).build();
            uint64_t removedLocalizedEndpoints = endpointLocalizedQuery.remove();
            if (removedLocalizedEndpoints > 0) {
                LOG("Deleted %llu localized endpoint row(s) with deviceId: %s, endpointId: %s",
                    static_cast<unsigned long long>(removedLocalizedEndpoints), deviceId.c_str(), endpointId.c_str());
            }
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

std::optional<EndpointLocaleInfo> DeviceDAO::GetEndpointLocaleInfo(const std::string& deviceId,
                                                                   const std::string& endpointId,
                                                                   const std::string& locale) {
    if (!_endpointLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointLocalizedBox is not initialized");
    }

    try {
        auto query = _endpointLocaleInfoBox->query(
            EndpointLocaleInfo_::deviceId.equals(deviceId) &&
            EndpointLocaleInfo_::endpointId.equals(endpointId) &&
            EndpointLocaleInfo_::locale.equals(locale)
        ).build();
        auto results = query.find();
        if (!results.empty()) {
            return results[0];
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get localized endpoint info %s/%s/%s: %s",
              deviceId.c_str(), endpointId.c_str(), locale.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::UpsertEndpointLocaleInfo(const std::string& deviceId,
                                         const std::string& endpointId,
                                         const std::string& locale,
                                         const std::string& name) {
    if (!_endpointLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO endpointLocalizedBox is not initialized");
    }

    try {
        auto existing = GetEndpointLocaleInfo(deviceId, endpointId, locale);
        EndpointLocaleInfo row;
        if (existing.has_value()) {
            row = existing.value();
        } else {
            row.id = 0;
            row.deviceId = deviceId;
            row.endpointId = endpointId;
            row.locale = locale;
        }

        row.name = name;
        _endpointLocaleInfoBox->put(row);
    } catch (const obx::Exception& e) {
        ERROR("Failed to upsert localized endpoint info %s/%s/%s: %s",
              deviceId.c_str(), endpointId.c_str(), locale.c_str(), e.what());
        throw;
    }
}

std::optional<ExposeLocaleInfo> DeviceDAO::GetExposeLocaleInfo(const std::string& deviceId,
                                                               const std::string& endpointId,
                                                               const std::string& property,
                                                               const std::string& locale) {
    if (!_exposeLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO exposeLocalizedBox is not initialized");
    }

    try {
        auto query = _exposeLocaleInfoBox->query(
            ExposeLocaleInfo_::deviceId.equals(deviceId) &&
            ExposeLocaleInfo_::endpointId.equals(endpointId) &&
            ExposeLocaleInfo_::property.equals(property) &&
            ExposeLocaleInfo_::locale.equals(locale)
        ).build();
        auto results = query.find();
        if (!results.empty()) {
            return results[0];
        }
        return std::nullopt;
    } catch (const obx::Exception& e) {
        ERROR("Failed to get localized expose info %s/%s/%s/%s: %s",
              deviceId.c_str(), endpointId.c_str(), property.c_str(), locale.c_str(), e.what());
        throw;
    }
}

void DeviceDAO::UpsertExposeLocaleInfo(const std::string& deviceId,
                                       const std::string& endpointId,
                                       const std::string& property,
                                       const std::string& locale,
                                       const std::string& label,
                                       const std::string& description) {
    if (!_exposeLocaleInfoBox.has_value()) {
        throw std::runtime_error("DeviceDAO exposeLocalizedBox is not initialized");
    }

    try {
        auto existing = GetExposeLocaleInfo(deviceId, endpointId, property, locale);
        ExposeLocaleInfo row;
        if (existing.has_value()) {
            row = existing.value();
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
