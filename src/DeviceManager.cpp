#include "DeviceManager.h"
#include <functional>
#include <string_view>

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

// 성공한 ResultCode면 결과 JSON, 실패면 사람이 읽을 수 있는 메시지를 담은 Error.
core::Result<json> EnsureOk(core::ResultCode rc, std::string_view ctx)
{
    if (rc == core::SUCCESS || rc == core::RECEIVED || rc == core::SUCCESS_WITH_PARTIAL_FAILURE)
        return json{{"success", true}};
    return core::Err(rc, std::string(ctx) + " failed: " + core::GetResultCodeString(rc));
}

// tool 스펙과 실행 핸들러를 한 곳에 묶어 목록/디스패치 drift를 차단한다.
struct ToolEntry {
    json spec;
    std::function<core::Result<json>(DeviceManager&, const json&)> handler;
};

const std::map<std::string, ToolEntry>& DeviceTools()
{
    static const std::map<std::string, ToolEntry> tools = {
        {"list_devices", {
            FunctionSpec("list_devices",
                "List all registered devices with endpoints, exposes, and current state.",
                {{"type", "object"}, {"properties", json::object()}, {"required", json::array()}}),
            [](DeviceManager& m, const json&) -> core::Result<json> {
                return json(m.GetAllDevices());
            }
        }},
        {"get_device", {
            FunctionSpec("get_device",
                "Get a single device by device ID or friendly name.",
                {{"type", "object"},
                 {"properties", {{"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}}}},
                 {"required", {"deviceId"}}}),
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("deviceId"))
                    return core::Err(core::MISSING_ARGUMENT, "get_device requires 'deviceId'");
                auto dev = TRY(m.GetDevice(args.at("deviceId").get<std::string>()));
                return json(dev);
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("deviceId"))
                    return core::Err(core::MISSING_ARGUMENT, "set_device_state requires 'deviceId'");
                if (!args.contains("state"))
                    return core::Err(core::MISSING_ARGUMENT, "set_device_state requires a 'state' object");
                jivi::model::Device dev = TRY(m.GetDevice(args.at("deviceId").get<std::string>()));
                return EnsureOk(m.SetDeviceState(dev.deviceId, args.at("state")), "set_device_state");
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("deviceId") || !args.contains("name"))
                    return core::Err(core::MISSING_ARGUMENT, "set_device_name requires 'deviceId' and 'name'");
                jivi::model::Device dev = TRY(m.GetDevice(args.at("deviceId").get<std::string>()));
                return EnsureOk(m.SetDeviceName(dev.deviceId, args.at("name").get<std::string>()), "set_device_name");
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("deviceId") || !args.contains("locationId"))
                    return core::Err(core::MISSING_ARGUMENT, "set_device_location requires 'deviceId' and 'locationId'");
                jivi::model::Device dev = TRY(m.GetDevice(args.at("deviceId").get<std::string>()));
                return EnsureOk(m.SetDeviceLocation(dev.deviceId, args.at("locationId").get<uint64_t>()), "set_device_location");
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("deviceId"))
                    return core::Err(core::MISSING_ARGUMENT, "remove_device requires 'deviceId'");
                jivi::model::Device dev = TRY(m.GetDevice(args.at("deviceId").get<std::string>()));
                bool force = args.value("force", false);
                bool block = args.value("block", false);
                return EnsureOk(m.RemoveDevice(dev.deviceId, force, block), "remove_device");
            }
        }},
        {"list_locations", {
            FunctionSpec("list_locations",
                "List all location labels assigned to devices.",
                {{"type", "object"}, {"properties", json::object()}, {"required", json::array()}}),
            [](DeviceManager& m, const json&) -> core::Result<json> {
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("value"))
                    return core::Err(core::MISSING_ARGUMENT, "create_location requires 'value'");
                uint64_t id = TRY(m.CreateLocation(args.at("value").get<std::string>()));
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("locationId") || !args.contains("value"))
                    return core::Err(core::MISSING_ARGUMENT, "update_location requires 'locationId' and 'value'");
                return EnsureOk(m.UpdateLocation(
                    args.at("locationId").get<uint64_t>(),
                    args.at("value").get<std::string>()), "update_location");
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("locationId"))
                    return core::Err(core::MISSING_ARGUMENT, "delete_location requires 'locationId'");
                return EnsureOk(m.DeleteLocation(args.at("locationId").get<uint64_t>()), "delete_location");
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
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("protocol"))
                    return core::Err(core::MISSING_ARGUMENT, "start_pairing requires 'protocol' (zigbee|matter)");
                int duration = args.value("duration", 120);
                return EnsureOk(m.StartPairing(args.at("protocol").get<std::string>(), duration), "start_pairing");
            }
        }},
        {"stop_pairing", {
            FunctionSpec("stop_pairing",
                "Stop device pairing for zigbee or matter protocol.",
                {{"type", "object"},
                 {"properties", {{"protocol", {{"type", "string"}, {"enum", {"zigbee", "matter"}}}}}},
                 {"required", {"protocol"}}}),
            [](DeviceManager& m, const json& args) -> core::Result<json> {
                if (!args.contains("protocol"))
                    return core::Err(core::MISSING_ARGUMENT, "stop_pairing requires 'protocol' (zigbee|matter)");
                return EnsureOk(m.StopPairing(args.at("protocol").get<std::string>()), "stop_pairing");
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
            "'. Call list_devices to see valid deviceId / friendly names.");
    auto d = device->GetJiviModelDevice();
    if (d.type == "Coordinator")   // Coordinator(허브)는 노출하지 않는다
        return core::Err(core::NOT_FOUND,
            "No device matches id-or-name '" + deviceId +
            "'. Call list_devices to see valid deviceId / friendly names.");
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
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& [name, entry] : DeviceTools())
        arr.push_back(entry.spec);
    return arr;
}

core::Result<nlohmann::json> DeviceManager::CallTool(const std::string& toolName, const nlohmann::json& args)
{
    auto it = DeviceTools().find(toolName);
    if (it == DeviceTools().end()) {
        std::string known;
        for (const auto& [name, _] : DeviceTools()) {
            if (!known.empty()) known += ", ";
            known += name;
        }
        return core::Err(core::INVALID_ARGUMENT,
            "Unknown tool '" + toolName + "'. Available tools: " + known);
    }
    // 핸들러 내부의 nlohmann .get()/.at()이 타입 불일치 등으로 던질 수 있으므로
    // JSON 경계에서 잡아 사람이 읽을 수 있는 Error로 변환한다(예외가 LLM 경로로 새지 않음).
    try {
        return it->second.handler(*this, args);
    } catch (const std::exception& e) {
        return core::Err(core::INVALID_ARGUMENT,
            std::string("Tool '") + toolName + "' argument error: " + e.what());
    }
}
