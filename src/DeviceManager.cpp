#include "DeviceManager.h"

#define DEVICE_DBUS_PATH_PREFIX "/com/jivi/DeviceManager/Device/"

DeviceManager::DeviceManager(sdbus::IConnection& connection)
    : AdaptorInterfaces(connection, sdbus::ObjectPath{DEVICE_MANAGER_DBUS_PATH})
    , _connection(&connection)
    , _zigbeeController(nullptr)
    , _matterController(nullptr) {
    LOG("DeviceManager initialized.");

    // sdbus-c++ 권장 패턴: AdaptorInterfaces 사용 시 registerAdaptor() 호출 필수
    registerAdaptor();

    // RestoreBackup -> Controller 생성 순서. 기존 등록되어 있던 device인지 판단할 데이터가 필요.
    RestoreBackup();
    ControllerBase::SetDeviceIdNameMap(&_deviceIdNameMap);
    ControllerBase::SetCallback(std::bind(&DeviceManager::DeviceAdded, this, std::placeholders::_1),
                                std::bind(&DeviceManager::DeviceRemoved, this, std::placeholders::_1));
    _zigbeeController = std::make_unique<ZigbeeController>(connection);
    _matterController = std::make_unique<MatterController>(connection);
}

DeviceManager::~DeviceManager() {
    unregisterAdaptor();
    // _zigbeeController, _matterController는 멤버 소멸 시 자동 해제됨
}

void DeviceManager::RestoreBackup() {
    // deviceId, deviceName 데이터를 읽어와서 _deviceIdNameMap에 저장
    _deviceIdNameMap = DeviceDAO::GetInstance().ReadAllDevicesIdName();
}

std::map<std::string, std::string> DeviceManager::GetDeviceIdPathMap() {
    std::map<std::string, std::string> deviceIdPathMap;
    for (const auto& [deviceId, deviceName] : _deviceIdNameMap) {
        (void)deviceName;  // unused
        deviceIdPathMap[deviceId] = GetDeviceDbusPath(deviceId);
    }
    return deviceIdPathMap;
}

// DBus adaptor 인터페이스 구현 - GetDeviceIdPathMap()을 위임
// DBus 인터페이스 이름과 내부 구현 메서드 이름을 분리하기 위해 존재
std::map<std::string, std::string> DeviceManager::GetDeviceIdPathList() {
    return GetDeviceIdPathMap();
}

std::string DeviceManager::GetDeviceDbusPath(const std::string& deviceId) {
    return std::string(DEVICE_DBUS_PATH_PREFIX) + deviceId;
}

void DeviceManager::DeviceAdded(const std::string& deviceId) {
    _deviceIdNameMap[deviceId] = deviceId;
    DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(deviceId, deviceId);
    EmitDeviceAdded(deviceId, GetDeviceDbusPath(deviceId));
}

void DeviceManager::DeviceRemoved(const std::string& deviceId) {
    std::string devicePath = GetDeviceDbusPath(deviceId);
    _deviceIdNameMap.erase(deviceId);
    DeviceDAO::GetInstance().DeleteDevice(deviceId);
    EmitDeviceRemoved(deviceId, devicePath);
}

void DeviceManager::EmitDeviceAdded(const std::string& deviceId, const std::string& devicePath) {
    LOG("EmitDeviceAdded: %s, %s", deviceId.c_str(), devicePath.c_str());
    emitDeviceAdded(deviceId, devicePath);
}

void DeviceManager::EmitDeviceRemoved(const std::string& deviceId, const std::string& devicePath) {
    LOG("EmitDeviceRemoved: %s, %s", deviceId.c_str(), devicePath.c_str());
    emitDeviceRemoved(deviceId, devicePath);
}

int32_t DeviceManager::RequestDeviceRemove(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    LOG("[DBus] RequestDeviceRemove called with: %s, %d, %d", deviceId.c_str(), forceRemove, block);
    return static_cast<int32_t>(RemoveDevice(deviceId, forceRemove, block));
}

int32_t DeviceManager::RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    LOG("[DBus] RequestSetDeviceName called with: %s, %s", deviceId.c_str(), deviceName.c_str());
    return static_cast<int32_t>(SetDeviceName(deviceId, deviceName));
}

std::vector<sdbus::Struct<uint64_t, std::string>> DeviceManager::GetLocationList() {
    auto list = DeviceDAO::GetInstance().GetLocationList();
    std::vector<sdbus::Struct<uint64_t, std::string>> result;
    result.reserve(list.size());
    for (const auto& loc : list) {
        result.push_back(sdbus::Struct<uint64_t, std::string>{loc.id, loc.value});
    }
    return result;
}

std::tuple<uint64_t, int32_t> DeviceManager::CreateLocation(const std::string& value) {
    try {
        auto [locationId, created] = DeviceDAO::GetInstance().CreateLocation(value);
        int32_t resultCode = created ? static_cast<int32_t>(dbus::ResultCode::SUCCESS)
                                     : static_cast<int32_t>(dbus::ResultCode::ALREADY_EXISTS);
        return {locationId, resultCode};
    } catch (const std::exception& e) {
        ERROR("CreateLocation failed: %s", e.what());
        return {0, static_cast<int32_t>(dbus::ResultCode::FAILED)};
    }
}

int32_t DeviceManager::UpdateLocation(const uint64_t& locationId, const std::string& value) {
    return static_cast<int32_t>(DeviceDAO::GetInstance().UpdateLocation(locationId, value));
}

int32_t DeviceManager::DeleteLocation(const uint64_t& locationId) {
    bool success = DeviceDAO::GetInstance().DeleteLocation(locationId);
    if (!success) {
        return static_cast<int32_t>(dbus::ResultCode::NOT_FOUND);
    }
    for (const auto& [deviceId, deviceName] : _deviceIdNameMap) {
        (void)deviceName;
        DeviceBase* device = GetDevice(deviceId);
        if (device != nullptr && device->GetLocationId() == locationId) {
            device->ResetLocation();
        }
    }
    return static_cast<int32_t>(dbus::ResultCode::SUCCESS);
}

dbus::ResultCode DeviceManager::RemoveDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    DeviceBase* targetDevice = GetDevice(deviceIdOrName);
    if (targetDevice != nullptr) {
        std::string deviceId = targetDevice->GetDeviceId();
        if (targetDevice->GetProtocolType() == "Zigbee") {
            result = _zigbeeController->RemoveDevice(deviceId, forceRemove, block);
        } else if (targetDevice->GetProtocolType() == "Matter") {
            result = _matterController->RemoveDevice(deviceId, forceRemove, block);
        } else {
            result = dbus::ResultCode::DEVICE_NOT_FOUND;
        }
    } else {
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    return result;
}

DeviceBase* DeviceManager::GetDevice(const std::string& deviceIdOrName) {
    // deviceIdOrName이 deviceId인지 deviceName인지 판단하여 deviceId를 반환
    // deviceId 의 일치 판단이 우선순위가 높음.
    std::string deviceId;
    [[maybe_unused]] int nameFound = 0;
    for (const auto& [devId, devName] : _deviceIdNameMap) {
        if (devId == deviceIdOrName) {
            deviceId = devId;
            break;
        } else if (devName == deviceIdOrName) {
            deviceId = devId;
            nameFound++;
        }
    }

    if (!deviceId.empty()) {
        // Zigbee 컨트롤러에서 검색
        DeviceBase* device = _zigbeeController->GetDevice(deviceId);
        if (device != nullptr) {
            return device;
        }

        // TODO: Matter 컨트롤러 구현 시 GetDevice 메서드 추가 후 활성화
        // device = _matterController->GetDevice(deviceId);
        // if (device != nullptr) {
        //     return device;
        // }
    }
    return nullptr;
}

dbus::ResultCode DeviceManager::SetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    // Device 객체를 찾아서 실제 Device의 SetDeviceName을 호출
    DeviceBase* device = GetDevice(deviceId);
    if (device != nullptr) {
        dbus::ResultCode result = device->SetDeviceName(deviceName);
        if (result == dbus::ResultCode::SUCCESS) {
            // Device의 SetDeviceName이 성공하면 _deviceIdNameMap도 동기화
            _deviceIdNameMap[deviceId] = deviceName;
        }
        TEST("result: %s", dbus::GetResultCodeString(result).c_str());
        return result;
    } else {
        TEST("result: %s", dbus::GetResultCodeString(dbus::ResultCode::DEVICE_NOT_FOUND).c_str());
        return dbus::ResultCode::DEVICE_NOT_FOUND;
    }
}
