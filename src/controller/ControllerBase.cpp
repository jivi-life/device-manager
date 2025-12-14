#include "controller/ControllerBase.h"

// static 멤버 변수 초기화
std::map<std::string, std::string>* ControllerBase::_deviceIdNameMap = nullptr;
ControllerBase::DeviceAddRemoveCallback ControllerBase::_deviceAddCallback = nullptr;
ControllerBase::DeviceAddRemoveCallback ControllerBase::_deviceRemoveCallback = nullptr;

ControllerBase::ControllerBase(GDBusConnection* connection, const std::string& dbusObjectPath)
    : _connection(connection), _dbusSkeleton(nullptr), _dbusObjectPath(dbusObjectPath) {
    if (!InitializeDBus()) {
        ERROR("Failed to initialize DBus for Controller at %s", dbusObjectPath.c_str());
    }
}

ControllerBase::~ControllerBase() {
    CleanupDBus();
}

bool ControllerBase::InitializeDBus() {
    _dbusSkeleton = jivi_device_manager_controller_skeleton_new();
    if (!_dbusSkeleton) {
        ERROR("Failed to create JiviDeviceManagerController skeleton");
        return false;
    }

    // 메서드 핸들러 연결
    g_signal_connect(_dbusSkeleton, "handle-start-pairing",
                     G_CALLBACK(OnHandleStartPairing), this);
    g_signal_connect(_dbusSkeleton, "handle-stop-pairing",
                     G_CALLBACK(OnHandleStopPairing), this);

    GError* error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton),
                                          _connection,
                                          _dbusObjectPath.c_str(),
                                          &error)) {
        ERROR("Failed to export Controller DBus interface at %s: %s", 
              _dbusObjectPath.c_str(), error->message);
        g_error_free(error);
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
        return false;
    }

    LOG("Controller DBus interface exported at %s", _dbusObjectPath.c_str());
    return true;
}

void ControllerBase::CleanupDBus() {
    if (_dbusSkeleton) {
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton));
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
    }
}

void ControllerBase::EmitPairingCountdown(int32_t countdownSec) {
    if (_dbusSkeleton) {
        LOG("EmitPairingCountdown: %d", countdownSec);
        jivi_device_manager_controller_emit_pairing_countdown(
            JIVI_DEVICE_MANAGER_CONTROLLER(_dbusSkeleton), countdownSec);
    }
}

void ControllerBase::EmitControllerStateChanged(bool state) {
    if (_dbusSkeleton) {
        LOG("EmitControllerStateChanged: %d", state);
        jivi_device_manager_controller_emit_controller_state_changed(
            JIVI_DEVICE_MANAGER_CONTROLLER(_dbusSkeleton), state);
    }
}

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

// DBus 메서드 핸들러 구현
gboolean ControllerBase::OnHandleStartPairing(JiviDeviceManagerController* object,
                                              GDBusMethodInvocation* invocation,
                                              gint time,
                                              gpointer user_data) {
    auto* self = static_cast<ControllerBase*>(user_data);
    LOG("[DBus] StartPairing called with time: %d", time);

    int32_t resultCode = self->OnStartPairing(time);
    jivi_device_manager_controller_complete_start_pairing(object, invocation, resultCode);
    return TRUE;
}

gboolean ControllerBase::OnHandleStopPairing(JiviDeviceManagerController* object,
                                             GDBusMethodInvocation* invocation,
                                             gpointer user_data) {
    auto* self = static_cast<ControllerBase*>(user_data);
    LOG("[DBus] StopPairing called");

    int32_t resultCode = self->OnStopPairing();
    jivi_device_manager_controller_complete_stop_pairing(object, invocation, resultCode);
    return TRUE;
}
