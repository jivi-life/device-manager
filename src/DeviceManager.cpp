#include "DeviceManager.h"

DeviceManager::DeviceManager()
{
    LOG("DeviceManager initialized.");
    RestoreBackup();
    ControllerBase::SetDeviceIdNameMap(&_deviceIdNameMap);
    ControllerBase::SetCallback(
        [this](const std::string& id) { OnDeviceAdded(id); },
        [this](const std::string& id) { OnDeviceRemoved(id); });

    _zigbeeController = std::make_unique<ZigbeeController>();
    _matterController = std::make_unique<MatterController>();
}

void DeviceManager::RestoreBackup()
{
    _deviceIdNameMap = DeviceDAO::GetInstance().ReadAllDevicesIdName();
}

void DeviceManager::OnDeviceAdded(const std::string& deviceId)
{
    _deviceIdNameMap[deviceId] = deviceId;
    DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(deviceId, deviceId);
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("DeviceAdded", {{"deviceId", deviceId}});
}

void DeviceManager::OnDeviceRemoved(const std::string& deviceId)
{
    _deviceIdNameMap.erase(deviceId);
    DeviceDAO::GetInstance().DeleteDevice(deviceId);
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("DeviceRemoved", {{"deviceId", deviceId}});
}

DeviceBase* DeviceManager::GetDeviceByIdOrName(const std::string& deviceIdOrName)
{
    std::string deviceId;
    for (const auto& [devId, devName] : _deviceIdNameMap) {
        if (devId == deviceIdOrName) { deviceId = devId; break; }
        if (devName == deviceIdOrName) deviceId = devId;
    }
    if (deviceId.empty()) return nullptr;

    DeviceBase* device = _zigbeeController->GetDevice(deviceId);
    return device;
}

std::vector<jivi::model::Device> DeviceManager::GetAllDevices()
{
    std::vector<jivi::model::Device> result;
    for (const auto& [id, device] : _zigbeeController->getDevicesMap()) {
        if (device) result.push_back(device->GetJiviModelDevice());
    }
    return result;
}

jivi::model::Device DeviceManager::GetDevice(const std::string& deviceId)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) throw core::NOT_FOUND;
    return device->GetJiviModelDevice();
}

core::ResultCode DeviceManager::SetDeviceName(const std::string& deviceId, const std::string& name)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    core::ResultCode rc = device->SetDeviceName(name);
    if (rc == core::SUCCESS) _deviceIdNameMap[deviceId] = name;
    return rc;
}

core::ResultCode DeviceManager::SetDeviceLocation(const std::string& deviceId, uint64_t locationId)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetLocation(locationId);
}

core::ResultCode DeviceManager::RemoveDevice(const std::string& deviceId, bool force, bool block)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;

    const std::string& proto = device->GetProtocolType();
    if (proto == "Zigbee") return _zigbeeController->RemoveDevice(deviceId, force, block);
    if (proto == "Matter") return _matterController->RemoveDevice(deviceId, force, block);
    return core::DEVICE_NOT_FOUND;
}

core::ResultCode DeviceManager::SetEndpointState(
    const std::string& deviceId,
    const std::string& endpointId,
    const nlohmann::json& state)
{
    ZigbeeDevice* device = _zigbeeController->GetDevice(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;

    auto& endpoints = device->GetEndpointObjectsMap();
    auto it = endpoints.find(endpointId);
    if (it == endpoints.end() || !it->second) return core::NOT_FOUND;
    return it->second->SetState(state);
}

std::vector<jivi::model::LocationInfo> DeviceManager::GetLocationList()
{
    return DeviceDAO::GetInstance().GetLocationList();
}

std::pair<uint64_t, core::ResultCode> DeviceManager::CreateLocation(const std::string& value)
{
    try {
        auto [locationId, created] = DeviceDAO::GetInstance().CreateLocation(value);
        return {locationId, created ? core::SUCCESS : core::ALREADY_EXISTS};
    } catch (const std::exception& e) {
        ERROR("CreateLocation failed: %s", e.what());
        return {0, core::FAILED};
    }
}

core::ResultCode DeviceManager::UpdateLocation(uint64_t locationId, const std::string& value)
{
    return DeviceDAO::GetInstance().UpdateLocation(locationId, value);
}

core::ResultCode DeviceManager::DeleteLocation(uint64_t locationId)
{
    bool success = DeviceDAO::GetInstance().DeleteLocation(locationId);
    if (!success) return core::NOT_FOUND;

    for (const auto& [deviceId, _] : _deviceIdNameMap) {
        DeviceBase* device = GetDeviceByIdOrName(deviceId);
        if (device && device->GetLocationId() == locationId)
            device->ResetLocation();
    }
    return core::SUCCESS;
}

core::ResultCode DeviceManager::StartPairing(const std::string& protocol, int durationSec)
{
    if (protocol == "zigbee") return _zigbeeController->StartPairing(durationSec);
    if (protocol == "matter") return _matterController->StartPairing(durationSec);
    return core::INVALID_ARGUMENT;
}

core::ResultCode DeviceManager::StopPairing(const std::string& protocol)
{
    if (protocol == "zigbee") return _zigbeeController->StopPairing();
    if (protocol == "matter") return _matterController->StopPairing();
    return core::INVALID_ARGUMENT;
}
