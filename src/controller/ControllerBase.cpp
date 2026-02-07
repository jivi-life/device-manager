#include "controller/ControllerBase.h"

// static 멤버 변수 초기화
std::map<std::string, std::string>* ControllerBase::_deviceIdNameMap = nullptr;
ControllerBase::DeviceAddRemoveCallback ControllerBase::_deviceAddCallback = nullptr;
ControllerBase::DeviceAddRemoveCallback ControllerBase::_deviceRemoveCallback = nullptr;

ControllerBase::ControllerBase(sdbus::IConnection& connection, const std::string& dbusObjectPath)
    : AdaptorInterfaces(connection, sdbus::ObjectPath{dbusObjectPath})
    , _connection(&connection)
    , _dbusObjectPath(dbusObjectPath) {
    registerAdaptor();
    LOG("Controller DBus interface exported at %s", _dbusObjectPath.c_str());
}

ControllerBase::~ControllerBase() {
    unregisterAdaptor();
}

int32_t ControllerBase::StartPairing(const int32_t& time) {
    LOG("[DBus] StartPairing called with time: %d", time);
    return static_cast<int32_t>(OnStartPairing(time));
}

int32_t ControllerBase::StopPairing() {
    LOG("[DBus] StopPairing called");
    return static_cast<int32_t>(OnStopPairing());
}

void ControllerBase::EmitPairingCountdown(int32_t countdownSec) {
    LOG("EmitPairingCountdown: %d", countdownSec);
    emitPairingCountdown(countdownSec);
}

void ControllerBase::EmitControllerStateChanged(bool state) {
    LOG("EmitControllerStateChanged: %d", state);
    emitControllerStateChanged(state);
}

// Device 추가/삭제 시 DeviceManager에게 알리기 위한 콜백 등록
bool ControllerBase::SetCallback(DeviceAddRemoveCallback deviceAddCallback, DeviceAddRemoveCallback deviceRemoveCallback) {
    _deviceAddCallback = deviceAddCallback;
    _deviceRemoveCallback = deviceRemoveCallback;

    if (_deviceAddCallback == nullptr || _deviceRemoveCallback == nullptr) {
        ERROR("Failed to set callback");
        return false;
    }
    return true;
}

void ControllerBase::SetDeviceIdNameMap(std::map<std::string, std::string>* deviceIdNameMap) {
    _deviceIdNameMap = deviceIdNameMap;
}

void ControllerBase::UpdateDeviceName(const std::string& deviceId, const std::string& deviceName) {
    if (_deviceIdNameMap) {
        (*_deviceIdNameMap)[deviceId] = deviceName;
    }
}

void ControllerBase::DeviceAdded(const std::string& deviceId) {
    if (_deviceAddCallback) {
        _deviceAddCallback(deviceId);
    }
}

void ControllerBase::DeviceRemoved(const std::string& deviceId) {
    if (_deviceRemoveCallback) {
        _deviceRemoveCallback(deviceId);
    }
}
