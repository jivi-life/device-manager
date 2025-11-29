#include "controller/database/DeviceDAO.h"

DeviceDAO::DeviceDAO() : _box(Database::GetInstance().GetStore()) {
}

void DeviceDAO::InsertOrUpdateDeviceIdName(const std::string& deviceId, const std::string& deviceName) {
    try {
        // deviceId에 unique index가 있어서, 충돌 시 ObjectBox가 자동으로 처리
        // 기존 레코드가 있으면 업데이트, 없으면 삽입
        auto existingDevice = GetDeviceByDeviceId(deviceId);
        
        DeviceIdName device;
        if (existingDevice.has_value()) {
            // 기존 디바이스 업데이트
            device = existingDevice.value();
            device.deviceName = deviceName;
            _box.put(device);
            LOG("Updated device: %s -> %s", deviceId.c_str(), deviceName.c_str());
        } else {
            // 새 디바이스 삽입
            device.id = 0; // ObjectBox가 자동으로 할당
            device.deviceId = deviceId;
            device.deviceName = deviceName;
            _box.put(device);
            LOG("Inserted device: %s -> %s", deviceId.c_str(), deviceName.c_str());
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to insert/update device %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

std::map<std::string, std::string> DeviceDAO::ReadAllDevicesIdName() {
    std::map<std::string, std::string> devices;
    
    try {
        // getAll()은 unique_ptr의 벡터를 반환하며, nullptr은 반환하지 않음
        auto allDevices = _box.getAll();
        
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
    try {
        // Query를 사용하여 직접 삭제 (더 효율적)
        auto query = _box.query(DeviceIdName_::deviceId.equals(deviceId)).build();
        uint64_t removedCount = query.remove();
        
        if (removedCount > 0) {
            LOG("Deleted %llu device(s) with deviceId: %s", 
                static_cast<unsigned long long>(removedCount), deviceId.c_str());
        } else {
            LOG("Device not found for deletion: %s", deviceId.c_str());
        }
    } catch (const obx::Exception& e) {
        ERROR("Failed to delete device %s: %s", deviceId.c_str(), e.what());
        throw;
    }
}

std::optional<DeviceIdName> DeviceDAO::GetDeviceByDeviceId(const std::string& deviceId) {
    try {
        auto query = _box.query(DeviceIdName_::deviceId.equals(deviceId)).build();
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
