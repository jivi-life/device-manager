#include "DeviceManager.h"

// MCP tool 정의/등록(DeviceManager::RegisterTools)은 DeviceManagerTools.cpp로 분리되어 있다.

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

    RegisterTools();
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
        if (!device) continue;
        auto d = device->GetJiviModelDevice();
        if (d.type == "Coordinator") continue;   // Coordinator(허브)는 목록에서 제외
        result.push_back(std::move(d));
    }
    return result;
}

core::Result<jivi::model::Device> DeviceManager::GetDevice(const std::string& deviceId)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device)
        return core::Err(core::NOT_FOUND,
            "No device matches id-or-name '" + deviceId +
            "'. Use a valid deviceId / friendly name from the provided device list.");
    auto d = device->GetJiviModelDevice();
    if (d.type == "Coordinator")   // Coordinator(허브)는 노출하지 않는다
        return core::Err(core::NOT_FOUND,
            "No device matches id-or-name '" + deviceId +
            "'. Use a valid deviceId / friendly name from the provided device list.");
    return d;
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

core::ResultCode DeviceManager::SetEndpointName(
    const std::string& deviceId, const std::string& endpointId, const std::string& name)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetEndpointName(endpointId, name);
}

core::ResultCode DeviceManager::SetEndpointLocation(
    const std::string& deviceId, const std::string& endpointId, uint64_t locationId)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetEndpointLocation(endpointId, locationId);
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

core::ResultCode DeviceManager::SetDeviceState(
    const std::string& deviceId,
    const nlohmann::json& state)
{
    ZigbeeDevice* device = _zigbeeController->GetDevice(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetState(state);
}

std::vector<jivi::model::LocationInfo> DeviceManager::GetLocationList()
{
    return DeviceDAO::GetInstance().GetLocationList();
}

core::Result<uint64_t> DeviceManager::CreateLocation(const std::string& value)
{
    // DeviceDAO는 ObjectBox 예외를 던지는 어댑터다. 여기(경계)에서 잡아 Error로 변환해
    // 상위(라우트/LLM)로는 예외가 새지 않게 한다.
    try {
        auto [locationId, created] = DeviceDAO::GetInstance().CreateLocation(value);
        if (!created)
            return core::Err(core::ALREADY_EXISTS, "Location '" + value + "' already exists");
        return locationId;
    } catch (const std::exception& e) {
        ERROR("CreateLocation failed: %s", e.what());
        return core::Err(core::FAILED, std::string("CreateLocation failed: ") + e.what());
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

nlohmann::json DeviceManager::GetToolList()
{
    return _tools.ListTools();
}

core::Result<nlohmann::json> DeviceManager::CallTool(const std::string& toolName, const nlohmann::json& args)
{
    return _tools.Call(toolName, args);
}
