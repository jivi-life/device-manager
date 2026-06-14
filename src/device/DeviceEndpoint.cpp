#include "device/DeviceEndpoint.h"
#include "jivi_core/common/util/log.h"
#include "database/DeviceDAO.h"
#include "controller/ControllerBase.h"

DeviceEndpoint::DeviceEndpoint(const std::string& endpointId,
                               const std::string& deviceId,
                               std::map<std::string, jivi::model::Expose> exposes)
    : _endpointId(endpointId)
    , _deviceId(deviceId)
    , _endpointName(endpointId)
    , _exposes(std::move(exposes))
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

jivi::model::Endpoint DeviceEndpoint::BuildEndpoint() const
{
    // 제어점 식별/관리 정보만 노출한다. exposes/state는 device 레벨로 평탄화되었다.
    jivi::model::Endpoint ep;
    ep.endpointId = _endpointId;
    ep.name       = _endpointName;
    ep.locationId = _locationId;
    return ep;
}

core::ResultCode DeviceEndpoint::SetEndpointName(const std::string& endpointName)
{
    if (_endpointName != endpointName) {
        _endpointName = endpointName;
        DeviceDAO::GetInstance().InsertOrUpdateEndpointIdName(_deviceId, _endpointId, endpointName);
        LOG("Endpoint name updated: %s/%s -> %s", _deviceId.c_str(), _endpointId.c_str(), endpointName.c_str());
        if (ControllerBase::GetBroadcaster())
            ControllerBase::GetBroadcaster()->Publish("EndpointNameChanged",
                {{"deviceId", _deviceId}, {"endpointId", _endpointId}, {"name", endpointName}});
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
        if (ControllerBase::GetBroadcaster())
            ControllerBase::GetBroadcaster()->Publish("EndpointLocationChanged",
                {{"deviceId", _deviceId}, {"endpointId", _endpointId}, {"locationId", locationId}});
    }
    return core::ResultCode::SUCCESS;
}
