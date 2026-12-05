// DeviceManager의 MCP tool 정의 전용 파일.
// tool 스펙(inputSchema)과 실행 핸들러만 모아 관리한다 — 비즈니스 로직(DeviceManager.cpp)과 분리.
#include "DeviceManager.h"
#include <string_view>

namespace {

using nlohmann::json;

// 성공한 ResultCode면 결과 JSON, 실패면 사람이 읽을 수 있는 메시지를 담은 Error.
core::Result<json> EnsureOk(core::ResultCode rc, std::string_view ctx)
{
    if (rc == core::SUCCESS || rc == core::RECEIVED || rc == core::SUCCESS_WITH_PARTIAL_FAILURE)
        return json{{"success", true}};
    return core::Err(rc, std::string(ctx) + " failed: " + core::GetResultCodeString(rc));
}

} // namespace

// MCP tool들을 _tools에 등록한다. 핸들러는 this를 캡처하므로 인자는 tool arguments(json)뿐이다.
// (spec inputSchema와 핸들러를 한 곳에 묶어 목록/디스패치 drift를 차단한다)
void DeviceManager::RegisterTools()
{
    using nlohmann::json;
    // list_devices: 모든 기기 정보를 LLM에 한 번에 노출하는 tool. device-manager 사용 최소 룰
    // (모든 devices를 가져오는 함수를 LLM tool로 노출하지 않고 시스템 코드가 가져와 파싱)에 따라
    // 비활성화한다. 시스템 측은 REST GET /api/v1/devices(=GetAllDevices)로 받아 직접 파싱한다.
    // 필요 시 아래 블록의 주석을 해제하면 tool로 다시 제공된다.
    /*
    _tools.Register("list_devices",
        "List all registered devices with endpoints, exposes, and current state.",
        {{"type", "object"}, {"properties", json::object()}, {"required", json::array()}},
        [this](const json&) -> core::Result<json> {
            return json(GetAllDevices());
        });
    */

    _tools.Register("get_device",
        "Get a single device by device ID or friendly name.",
        {{"type", "object"},
         {"properties", {
             {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
             {"locale", {{"type", "string"}, {"description", "Optional locale for label/description (e.g. 'ko'); omit for original"}}}
         }},
         {"required", {"deviceId"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("deviceId"))
                return core::Err(core::MISSING_ARGUMENT, "get_device requires 'deviceId'");
            auto dev = TRY(GetDevice(args.at("deviceId").get<std::string>(), args.value("locale", "")));
            return json(dev);
        });

    _tools.Register("set_device_state",
        "Set one or more controllable properties on a device (turn a light on, set brightness, "
        "control a specific gang of a multi-gang switch). The property name selects the control "
        "point: e.g. {\"state_left\": \"ON\"} controls the left gang, {\"state\": \"ON\"} a "
        "single-control device. Discover valid property names from the device's exposes "
        "(get_device); prefer exposes with role 'primary' for on/off control.",
        {{"type", "object"},
         {"properties", {
             {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
             {"state", {{"type", "object"}, {"description", "property -> value map, e.g. {\"state\":\"ON\"} or {\"state_left\":\"ON\",\"brightness\":120}"}}}
         }},
         {"required", {"deviceId", "state"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("deviceId"))
                return core::Err(core::MISSING_ARGUMENT, "set_device_state requires 'deviceId'");
            if (!args.contains("state"))
                return core::Err(core::MISSING_ARGUMENT, "set_device_state requires a 'state' object");
            jivi::model::Device dev = TRY(GetDevice(args.at("deviceId").get<std::string>(), ""));
            return EnsureOk(SetDeviceState(dev.deviceId, args.at("state")), "set_device_state");
        });

    _tools.Register("set_device_name",
        "Rename a device by device ID or friendly name.",
        {{"type", "object"},
         {"properties", {
             {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
             {"name", {{"type", "string"}, {"description", "New display name"}}}
         }},
         {"required", {"deviceId", "name"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("deviceId") || !args.contains("name"))
                return core::Err(core::MISSING_ARGUMENT, "set_device_name requires 'deviceId' and 'name'");
            jivi::model::Device dev = TRY(GetDevice(args.at("deviceId").get<std::string>(), ""));
            return EnsureOk(SetDeviceName(dev.deviceId, args.at("name").get<std::string>()), "set_device_name");
        });

    _tools.Register("set_device_location",
        "Assign a location to a device. Use locationId 0 to clear.",
        {{"type", "object"},
         {"properties", {
             {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
             {"locationId", {{"type", "integer"}, {"description", "Location ID from list_locations; 0 = unset"}}}
         }},
         {"required", {"deviceId", "locationId"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("deviceId") || !args.contains("locationId"))
                return core::Err(core::MISSING_ARGUMENT, "set_device_location requires 'deviceId' and 'locationId'");
            jivi::model::Device dev = TRY(GetDevice(args.at("deviceId").get<std::string>(), ""));
            return EnsureOk(SetDeviceLocation(dev.deviceId, args.at("locationId").get<uint64_t>()), "set_device_location");
        });

    _tools.Register("remove_device",
        "Permanently remove a device from the network.",
        {{"type", "object"},
         {"properties", {
             {"deviceId", {{"type", "string"}, {"description", "Device ID or friendly name"}}},
             {"force", {{"type", "boolean"}, {"default", false}, {"description", "Force remove (Zigbee)"}}},
             {"block", {{"type", "boolean"}, {"default", false}, {"description", "Block re-joining"}}}
         }},
         {"required", {"deviceId"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("deviceId"))
                return core::Err(core::MISSING_ARGUMENT, "remove_device requires 'deviceId'");
            jivi::model::Device dev = TRY(GetDevice(args.at("deviceId").get<std::string>(), ""));
            bool force = args.value("force", false);
            bool block = args.value("block", false);
            return EnsureOk(RemoveDevice(dev.deviceId, force, block), "remove_device");
        });

    _tools.Register("list_locations",
        "List all location labels assigned to devices.",
        {{"type", "object"}, {"properties", json::object()}, {"required", json::array()}},
        [this](const json&) -> core::Result<json> {
            return json(GetLocationList());
        });

    _tools.Register("create_location",
        "Create a new location label (e.g. living room).",
        {{"type", "object"},
         {"properties", {
             {"value", {{"type", "string"}, {"description", "Location label"}}}
         }},
         {"required", {"value"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("value"))
                return core::Err(core::MISSING_ARGUMENT, "create_location requires 'value'");
            uint64_t id = TRY(CreateLocation(args.at("value").get<std::string>()));
            return json{{"id", id}};
        });

    _tools.Register("update_location",
        "Update an existing location label.",
        {{"type", "object"},
         {"properties", {
             {"locationId", {{"type", "integer"}, {"description", "Location ID"}}},
             {"value", {{"type", "string"}, {"description", "New location label"}}}
         }},
         {"required", {"locationId", "value"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("locationId") || !args.contains("value"))
                return core::Err(core::MISSING_ARGUMENT, "update_location requires 'locationId' and 'value'");
            return EnsureOk(UpdateLocation(
                args.at("locationId").get<uint64_t>(),
                args.at("value").get<std::string>()), "update_location");
        });

    _tools.Register("delete_location",
        "Delete a location. Devices using it will have location cleared.",
        {{"type", "object"},
         {"properties", {
             {"locationId", {{"type", "integer"}, {"description", "Location ID"}}}
         }},
         {"required", {"locationId"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("locationId"))
                return core::Err(core::MISSING_ARGUMENT, "delete_location requires 'locationId'");
            return EnsureOk(DeleteLocation(args.at("locationId").get<uint64_t>()), "delete_location");
        });

    _tools.Register("start_pairing",
        "Start device pairing for zigbee or matter protocol.",
        {{"type", "object"},
         {"properties", {
             {"protocol", {{"type", "string"}, {"enum", {"zigbee", "matter"}}}},
             {"duration", {{"type", "integer"}, {"default", 120}, {"description", "Pairing duration in seconds"}}}
         }},
         {"required", {"protocol"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("protocol"))
                return core::Err(core::MISSING_ARGUMENT, "start_pairing requires 'protocol' (zigbee|matter)");
            int duration = args.value("duration", 120);
            return EnsureOk(StartPairing(args.at("protocol").get<std::string>(), duration), "start_pairing");
        });

    _tools.Register("stop_pairing",
        "Stop device pairing for zigbee or matter protocol.",
        {{"type", "object"},
         {"properties", {{"protocol", {{"type", "string"}, {"enum", {"zigbee", "matter"}}}}}},
         {"required", {"protocol"}}},
        [this](const json& args) -> core::Result<json> {
            if (!args.contains("protocol"))
                return core::Err(core::MISSING_ARGUMENT, "stop_pairing requires 'protocol' (zigbee|matter)");
            return EnsureOk(StopPairing(args.at("protocol").get<std::string>()), "stop_pairing");
        });
}
