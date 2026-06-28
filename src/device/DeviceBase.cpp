#include "device/DeviceBase.h"
#include "jivi_core/common/util/log.h"
#include "database/DeviceDAO.h"
#include "controller/ControllerBase.h"

DeviceBase::DeviceBase(const std::string& deviceId)
    : _deviceId(deviceId)
    , _protocolType("")
    , _deviceName(deviceId)
{
}

core::ResultCode DeviceBase::SetDeviceName(const std::string& deviceName)
{
    if (_deviceName != deviceName) {
        _deviceName = deviceName;
        DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(_deviceId, deviceName);
        ControllerBase::UpdateDeviceName(_deviceId, deviceName);
        EmitNameChanged(deviceName);
        LOG("Device name updated: %s -> %s", _deviceId.c_str(), deviceName.c_str());
    }
    return core::ResultCode::SUCCESS;
}

core::ResultCode DeviceBase::GetDeviceName(std::string& deviceName) const
{
    deviceName = _deviceName;
    return core::ResultCode::SUCCESS;
}

void DeviceBase::EmitNameChanged(const std::string& deviceName)
{
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("NameChanged",
            {{"deviceId", _deviceId}, {"name", deviceName}});
}

void DeviceBase::SetOnline(bool online)
{
    if (_online == online) return;
    _online = online;
    LOG("Device online state updated: %s -> %s", _deviceId.c_str(), _online ? "online" : "offline");
}

std::string DeviceBase::GetRegistrationState() const
{
    std::lock_guard<std::mutex> lock(_regStateMutex);
    return _registrationState;
}

void DeviceBase::SetRegistrationState(const std::string& state)
{
    {
        std::lock_guard<std::mutex> lock(_regStateMutex);
        if (_registrationState == state) return;
        _registrationState = state;
    }
    // DB에 persist(재시작 시 저장값 그대로 복원). MQTT 콜백/Insight 워커 스레드에서 호출된다.
    DeviceDAO::GetInstance().SetRegistrationState(_deviceId, state);
    LOG("Device registration state: %s -> %s", _deviceId.c_str(), state.c_str());
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("DeviceAdded",
            {{"deviceId", _deviceId}, {"registrationState", state}});
}

void DeviceBase::ResetLocation()
{
    SetLocation(0);
}

core::ResultCode DeviceBase::SetLocation(uint64_t locationId)
{
    if (locationId != 0) {
        auto value = DeviceDAO::GetInstance().GetLocationById(locationId);
        if (!value.has_value())
            return core::ResultCode::NOT_FOUND;
    }
    if (_locationId != locationId) {
        _locationId = locationId;
        DeviceDAO::GetInstance().SetDeviceLocationId(_deviceId, locationId);
        if (ControllerBase::GetBroadcaster())
            ControllerBase::GetBroadcaster()->Publish("LocationChanged",
                {{"deviceId", _deviceId}, {"locationId", locationId}});
        LOG("Device location updated: %s -> locationId %llu",
            _deviceId.c_str(), static_cast<unsigned long long>(locationId));
    }
    return core::ResultCode::SUCCESS;
}
