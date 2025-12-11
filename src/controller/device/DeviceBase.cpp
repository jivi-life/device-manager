#include "controller/device/DeviceBase.h"
#include "common/util/log.h"

Device::Device(GDBusConnection* connection, const std::string& deviceId)
    : _connection(connection), _dbusSkeleton(nullptr), _deviceId(deviceId) {
    _dbusObjectPath = std::string(DEVICE_DBUS_PATH_PREFIX) + deviceId;
    if (!InitializeDBus()) {
        ERROR("Failed to initialize DBus for Device: %s", deviceId.c_str());
    }
}

Device::~Device() {
    CleanupDBus();
}

bool Device::InitializeDBus() {
    _dbusSkeleton = jivi_device_manager_device_skeleton_new();
    if (!_dbusSkeleton) {
        ERROR("Failed to create JiviDeviceManagerDevice skeleton");
        return false;
    }

    // 메서드 핸들러 연결
    g_signal_connect(_dbusSkeleton, "handle-get-info",
                     G_CALLBACK(OnHandleGetInfo), this);
    g_signal_connect(_dbusSkeleton, "handle-get-state",
                     G_CALLBACK(OnHandleGetState), this);
    g_signal_connect(_dbusSkeleton, "handle-set-state",
                     G_CALLBACK(OnHandleSetState), this);

    GError* error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton),
                                          _connection,
                                          _dbusObjectPath.c_str(),
                                          &error)) {
        ERROR("Failed to export Device DBus interface at %s: %s",
              _dbusObjectPath.c_str(), error->message);
        g_error_free(error);
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
        return false;
    }

    LOG("Device DBus interface exported at %s", _dbusObjectPath.c_str());
    return true;
}

void Device::CleanupDBus() {
    if (_dbusSkeleton) {
        LOG("Device DBus interface unexported at %s", _dbusObjectPath.c_str());
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton));
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
    }
}

void Device::EmitStateNotify(const std::string& stateJson) {
    if (_dbusSkeleton) {
        LOG("Device EmitStateNotify: %s", stateJson.c_str());
        jivi_device_manager_device_emit_state_notify(
            JIVI_DEVICE_MANAGER_DEVICE(_dbusSkeleton), stateJson.c_str());
    }
}

void Device::EmitStateChanged(const std::string& stateJson) {
    if (_dbusSkeleton) {
        LOG("Device EmitStateChanged: %s", stateJson.c_str());
        jivi_device_manager_device_emit_state_changed(
            JIVI_DEVICE_MANAGER_DEVICE(_dbusSkeleton), stateJson.c_str());
    }
}

void Device::EmitInfoUpdated(const std::string& infoJson) {
    if (_dbusSkeleton) {
        LOG("Device EmitInfoUpdated: %s", infoJson.c_str());
        jivi_device_manager_device_emit_info_updated(
            JIVI_DEVICE_MANAGER_DEVICE(_dbusSkeleton), infoJson.c_str());
    }
}

// DBus 메서드 핸들러 구현
gboolean Device::OnHandleGetInfo(JiviDeviceManagerDevice* object,
                                 GDBusMethodInvocation* invocation,
                                 gpointer user_data) {
    auto* self = static_cast<Device*>(user_data);
    LOG("[DBus] GetInfo called for device: %s", self->_deviceId.c_str());

    Json::Value deviceInfoJson = self->GetDeviceInfoJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    std::string jsonStr = Json::writeString(writer, deviceInfoJson);

    jivi_device_manager_device_complete_get_info(object, invocation, jsonStr.c_str());
    return TRUE;
}

gboolean Device::OnHandleGetState(JiviDeviceManagerDevice* object,
                                  GDBusMethodInvocation* invocation,
                                  gpointer user_data) {
    auto* self = static_cast<Device*>(user_data);
    LOG("[DBus] GetState called for device: %s", self->_deviceId.c_str());

    Json::Value deviceStateJson = self->GetDeviceStateJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    std::string jsonStr = Json::writeString(writer, deviceStateJson);

    jivi_device_manager_device_complete_get_state(object, invocation, jsonStr.c_str());
    return TRUE;
}

gboolean Device::OnHandleSetState(JiviDeviceManagerDevice* object,
                                  GDBusMethodInvocation* invocation,
                                  const gchar* stateJson,
                                  gpointer user_data) {
    auto* self = static_cast<Device*>(user_data);
    LOG("[DBus] SetState called for device: %s with: %s", self->_deviceId.c_str(), stateJson);

    int32_t resultCode = self->RequestSet(std::string(stateJson));
    jivi_device_manager_device_complete_set_state(object, invocation, resultCode);
    return TRUE;
}

