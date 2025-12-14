// OBX_CPP_FILE은 정확히 하나의 .cpp 파일에서만 정의해야 함
#define OBX_CPP_FILE
#include "controller/database/DeviceDAO.h"

DeviceDAO::DeviceDAO() : _store(nullptr) {
    Initialize("build/devicemanager-obx");
    _deviceBox.emplace(GetStore());
    _endpointBox.emplace(GetStore());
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
            _endpointBox->put(endpoint);
            LOG("Inserted endpoint: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), endpointName.c_str());
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to insert/update endpoint %s/%s: %s", deviceId.c_str(), endpointId.c_str(), e.what());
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
    } catch (const obx::Exception& e) {
        ERROR("Failed to delete endpoint %s/%s: %s", deviceId.c_str(), endpointId.c_str(), e.what());
        throw;
    }
}
