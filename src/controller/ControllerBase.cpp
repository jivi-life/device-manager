#include "controller/ControllerBase.h"

std::map<std::string, std::string>* ControllerBase::_deviceIdNameMap = nullptr;
ControllerBase::DeviceAddRemoveCallback ControllerBase::_deviceAddCallback = nullptr;
ControllerBase::DeviceAddRemoveCallback ControllerBase::_deviceRemoveCallback = nullptr;
jivi::http::SseBroadcaster* ControllerBase::_broadcaster = nullptr;

ControllerBase::ControllerBase(const std::string& protocol)
    : _protocol(protocol)
{
    LOG("Controller initialized: %s", protocol.c_str());
}

ControllerBase::~ControllerBase() = default;

bool ControllerBase::SetCallback(DeviceAddRemoveCallback deviceAddCallback,
                                 DeviceAddRemoveCallback deviceRemoveCallback)
{
    _deviceAddCallback  = deviceAddCallback;
    _deviceRemoveCallback = deviceRemoveCallback;
    return _deviceAddCallback && _deviceRemoveCallback;
}

void ControllerBase::SetDeviceIdNameMap(std::map<std::string, std::string>* map)
{
    _deviceIdNameMap = map;
}

void ControllerBase::UpdateDeviceName(const std::string& deviceId, const std::string& deviceName)
{
    if (_deviceIdNameMap)
        (*_deviceIdNameMap)[deviceId] = deviceName;
}

void ControllerBase::SetBroadcaster(jivi::http::SseBroadcaster* broadcaster)
{
    _broadcaster = broadcaster;
}

void ControllerBase::EmitPairingCountdown(int32_t countdownSec)
{
    LOG("EmitPairingCountdown: %d", countdownSec);
    if (_broadcaster)
        _broadcaster->Publish("PairingCountdown",
            {{"protocol", _protocol}, {"countdown", countdownSec}});
}

void ControllerBase::EmitControllerStateChanged(bool state)
{
    LOG("EmitControllerStateChanged: %d", state);
    if (_broadcaster)
        _broadcaster->Publish("ControllerStateChanged",
            {{"protocol", _protocol}, {"state", state}});
}

void ControllerBase::DeviceAdded(const std::string& deviceId)
{
    if (_deviceAddCallback)
        _deviceAddCallback(deviceId);
}

void ControllerBase::DeviceRemoved(const std::string& deviceId)
{
    if (_deviceRemoveCallback)
        _deviceRemoveCallback(deviceId);
}
