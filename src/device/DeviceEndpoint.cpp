#include "device/DeviceEndpoint.h"
#include "jivi_core/common/util/log.h"
#include "database/DeviceDAO.h"
#include "controller/ControllerBase.h"

DeviceEndpoint::DeviceEndpoint(const std::string& endpointId,
                               const std::string& deviceId,
                               std::map<std::string, jivi::model::Expose> exposes,
                               GetStateCallback getState)
    : _endpointId(endpointId)
    , _deviceId(deviceId)
    , _endpointName(endpointId)
    , _exposes(std::move(exposes))
    , _getState(std::move(getState))
{
    auto endpointData = DeviceDAO::GetInstance().GetEndpointByDeviceIdAndEndpointId(deviceId, endpointId);
    if (endpointData.has_value()) {
        if (!endpointData->endpointName.empty()) {
            _endpointName = endpointData->endpointName;
            LOG("Restored endpoint name: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), _endpointName.c_str());
        }
        _locationId = endpointData->locationId;
    }
}

void DeviceEndpoint::EmitStateNotify(const nlohmann::json& state)
{
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("StateChanged",
            {{"deviceId", _deviceId}, {"endpointId", _endpointId}, {"state", state}});
}

void DeviceEndpoint::UpdateState(const nlohmann::json& receivedState)
{
    nlohmann::json notifyState = nlohmann::json::object();
    for (const auto& [key, expose] : _exposes) {
        const std::string& prop = expose.property.empty() ? key : expose.property;
        if (prop.empty()) continue;
        if (receivedState.contains(prop))
            notifyState[prop] = receivedState[prop];
    }
    if (!notifyState.empty())
        EmitStateNotify(notifyState);
}

jivi::model::Endpoint DeviceEndpoint::BuildEndpoint() const
{
    jivi::model::Endpoint ep;
    ep.protocolType = "Zigbee";
    ep.deviceId     = _deviceId;
    ep.endpointId   = _endpointId;
    ep.name         = _endpointName;
    ep.locationId   = _locationId;

    for (const auto& [key, expose] : _exposes) {
        (void)key;
        ep.exposes.push_back(expose);
    }

    // state 빌드 (자신의 property로 필터)
    nlohmann::json fullState = _getState ? _getState() : nlohmann::json::object();
    nlohmann::json stateJson = nlohmann::json::object();
    if (fullState.contains("state") && fullState["state"].is_object()) {
        const nlohmann::json& deviceState = fullState["state"];
        for (const auto& [key, expose] : _exposes) {
            const std::string& prop = expose.property.empty() ? key : expose.property;
            if (!prop.empty() && deviceState.contains(prop))
                stateJson[prop] = deviceState[prop];
        }
    }
    ep.state = stateJson;
    if (fullState.contains("lastSeen"))    ep.lastSeen    = fullState["lastSeen"].get<uint32_t>();
    if (fullState.contains("linkQuality")) ep.linkQuality = fullState["linkQuality"].get<uint8_t>();

    return ep;
}

core::ResultCode DeviceEndpoint::SetEndpointName(const std::string& endpointName)
{
    if (_endpointName != endpointName) {
        _endpointName = endpointName;
        DeviceDAO::GetInstance().InsertOrUpdateEndpointIdName(_deviceId, _endpointId, endpointName);
        LOG("Endpoint name updated: %s/%s -> %s", _deviceId.c_str(), _endpointId.c_str(), endpointName.c_str());
    }
    return core::ResultCode::SUCCESS;
}

core::ResultCode DeviceEndpoint::GetEndpointName(std::string& endpointName) const
{
    endpointName = _endpointName;
    return core::ResultCode::SUCCESS;
}

core::ResultCode DeviceEndpoint::SetEndpointLocation(uint64_t locationId)
{
    if (_locationId != locationId) {
        _locationId = locationId;
        DeviceDAO::GetInstance().SetEndpointLocationId(_deviceId, _endpointId, locationId);
        LOG("Endpoint location updated: %s/%s -> %llu",
            _deviceId.c_str(), _endpointId.c_str(), static_cast<unsigned long long>(locationId));
    }
    return core::ResultCode::SUCCESS;
}
