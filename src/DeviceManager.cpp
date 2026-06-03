#include "DeviceManager.h"
#include <functional>

namespace {

using nlohmann::json;

// OpenAI 호환 function tool 스펙 한 개를 만든다.
json FunctionSpec(std::string name, std::string description, json parameters)
{
    return {
        {"type", "function"},
        {"function", {
            {"name", std::move(name)},
            {"description", std::move(description)},
            {"parameters", std::move(parameters)}
        }}
    };
}

// 성공한 ResultCode를 결과 JSON으로, 실패면 throw.
json EnsureOk(core::ResultCode rc)
{
    if (rc != core::SUCCESS && rc != core::RECEIVED && rc != core::SUCCESS_WITH_PARTIAL_FAILURE)
        throw rc;
    return {{"success", true}};
}

// tool 스펙과 실행 핸들러를 한 곳에 묶어 목록/디스패치 drift를 차단한다.
struct ToolEntry {
    json spec;
    std::function<json(DeviceManager&, const json&)> handler;
};

const std::map<std::string, ToolEntry>& DeviceTools()
{
    static const std::map<std::string, ToolEntry> tools = {
        {"list_devices", {
            FunctionSpec("list_devices",
                "List all registered devices with endpoints, exposes, and current state.",
                {{"type", "object"}, {"properties", json::object()}, {"required", json::array()}}),
            [](DeviceManager& m, const json&) {
                return json(m.GetAllDevices());
            }
        }},
        {"get_device", {
            FunctionSpec("get_device",
                "Get a single device by device ID or friendly name.",
                {{"type", "object"},
                 {"properties", {{"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}}}},
                 {"required", {"deviceId"}}}),
            [](DeviceManager& m, const json& args) {
                return json(m.GetDevice(args.at("deviceId").get<std::string>()));
            }
        }},
        {"set_device_state", {
            FunctionSpec("set_device_state",
                "Set one or more controllable properties on a device (turn a light on, set brightness, "
                "control a specific gang of a multi-gang switch). The property name selects the control "
                "point: e.g. {\"state_left\": \"ON\"} controls the left gang, {\"state\": \"ON\"} a "
                "single-control device. Discover valid property names from the device's exposes "
                "(list_devices / get_device); prefer exposes with role 'primary' for on/off control.",
                {{"type", "object"},
                 {"properties", {
                     {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
                     {"state", {{"type", "object"}, {"description", "property -> value map, e.g. {\"state\":\"ON\"} or {\"state_left\":\"ON\",\"brightness\":120}"}}}
                 }},
                 {"required", {"deviceId", "state"}}}),
            [](DeviceManager& m, const json& args) {
                jivi::model::Device dev = m.GetDevice(args.at("deviceId").get<std::string>());
                return EnsureOk(m.SetDeviceState(dev.deviceId, args.at("state")));
            }
        }},
        {"set_device_name", {
            FunctionSpec("set_device_name",
                "Rename a device by device ID or friendly name.",
                {{"type", "object"},
                 {"properties", {
                     {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
                     {"name", {{"type", "string"}, {"description", "New display name"}}}
                 }},
                 {"required", {"deviceId", "name"}}}),
            [](DeviceManager& m, const json& args) {
                jivi::model::Device dev = m.GetDevice(args.at("deviceId").get<std::string>());
                return EnsureOk(m.SetDeviceName(dev.deviceId, args.at("name").get<std::string>()));
            }
        }},
        {"set_device_location", {
            FunctionSpec("set_device_location",
                "Assign a location to a device. Use locationId 0 to clear.",
                {{"type", "object"},
                 {"properties", {
                     {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
                     {"locationId", {{"type", "integer"}, {"description", "Location ID from list_locations; 0 = unset"}}}
                 }},
                 {"required", {"deviceId", "locationId"}}}),
            [](DeviceManager& m, const json& args) {
                jivi::model::Device dev = m.GetDevice(args.at("deviceId").get<std::string>());
                return EnsureOk(m.SetDeviceLocation(dev.deviceId, args.at("locationId").get<uint64_t>()));
            }
        }},
        {"remove_device", {
            FunctionSpec("remove_device",
                "Permanently remove a device from the network.",
                {{"type", "object"},
                 {"properties", {
                     {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
                     {"force", {{"type", "boolean"}, {"default", false}, {"description", "Force remove (Zigbee)"}}},
                     {"block", {{"type", "boolean"}, {"default", false}, {"description", "Block re-joining"}}}
                 }},
                 {"required", {"deviceId"}}}),
            [](DeviceManager& m, const json& args) {
                jivi::model::Device dev = m.GetDevice(args.at("deviceId").get<std::string>());
                bool force = args.value("force", false);
                bool block = args.value("block", false);
                return EnsureOk(m.RemoveDevice(dev.deviceId, force, block));
            }
        }},
        {"list_locations", {
            FunctionSpec("list_locations",
                "List all location labels assigned to devices.",
                {{"type", "object"}, {"properties", json::object()}, {"required", json::array()}}),
            [](DeviceManager& m, const json&) {
                return json(m.GetLocationList());
            }
        }},
        {"create_location", {
            FunctionSpec("create_location",
                "Create a new location label (e.g. living room).",
                {{"type", "object"},
                 {"properties", {
                     {"value", {{"type", "string"}, {"description", "Location label"}}}
                 }},
                 {"required", {"value"}}}),
            [](DeviceManager& m, const json& args) {
                auto [id, rc] = m.CreateLocation(args.at("value").get<std::string>());
                if (rc != core::SUCCESS)
                    throw rc;
                return json{{"id", id}};
            }
        }},
        {"update_location", {
            FunctionSpec("update_location",
                "Update an existing location label.",
                {{"type", "object"},
                 {"properties", {
                     {"locationId", {{"type", "integer"}, {"description", "Location ID"}}},
                     {"value", {{"type", "string"}, {"description", "New location label"}}}
                 }},
                 {"required", {"locationId", "value"}}}),
            [](DeviceManager& m, const json& args) {
                return EnsureOk(m.UpdateLocation(
                    args.at("locationId").get<uint64_t>(),
                    args.at("value").get<std::string>()));
            }
        }},
        {"delete_location", {
            FunctionSpec("delete_location",
                "Delete a location. Devices using it will have location cleared.",
                {{"type", "object"},
                 {"properties", {
                     {"locationId", {{"type", "integer"}, {"description", "Location ID"}}}
                 }},
                 {"required", {"locationId"}}}),
            [](DeviceManager& m, const json& args) {
                return EnsureOk(m.DeleteLocation(args.at("locationId").get<uint64_t>()));
            }
        }},
        {"start_pairing", {
            FunctionSpec("start_pairing",
                "Start device pairing for zigbee or matter protocol.",
                {{"type", "object"},
                 {"properties", {
                     {"protocol", {{"type", "string"}, {"enum", {"zigbee", "matter"}}}},
                     {"duration", {{"type", "integer"}, {"default", 120}, {"description", "Pairing duration in seconds"}}}
                 }},
                 {"required", {"protocol"}}}),
            [](DeviceManager& m, const json& args) {
                int duration = args.value("duration", 120);
                return EnsureOk(m.StartPairing(args.at("protocol").get<std::string>(), duration));
            }
        }},
        {"stop_pairing", {
            FunctionSpec("stop_pairing",
                "Stop device pairing for zigbee or matter protocol.",
                {{"type", "object"},
                 {"properties", {{"protocol", {{"type", "string"}, {"enum", {"zigbee", "matter"}}}}}},
                 {"required", {"protocol"}}}),
            [](DeviceManager& m, const json& args) {
                return EnsureOk(m.StopPairing(args.at("protocol").get<std::string>()));
            }
        }}
    };
    return tools;
}

} // namespace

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

nlohmann::json DeviceManager::GetToolList()
{
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& [name, entry] : DeviceTools())
        arr.push_back(entry.spec);
    return arr;
}

nlohmann::json DeviceManager::CallTool(const std::string& toolName, const nlohmann::json& args)
{
    auto it = DeviceTools().find(toolName);
    if (it == DeviceTools().end())
        throw core::INVALID_ARGUMENT;
    return it->second.handler(*this, args);
}
