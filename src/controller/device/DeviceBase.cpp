#include "controller/device/DeviceBase.h"
#include "common/util/log.h"
#include "controller/database/DeviceDAO.h"
#include "controller/ControllerBase.h"

DeviceBase::DeviceBase(GDBusConnection* connection, const std::string& deviceId)
    : _deviceId(deviceId), _protocolType(""), _connection(connection), _dbusSkeleton(nullptr), _deviceName(deviceId) {
    _dbusObjectPath = std::string(DEVICE_DBUS_PATH_PREFIX) + deviceId;
    if (!InitializeDBus()) {
        ERROR("Failed to initialize DBus for Device: %s", deviceId.c_str());
    }
}

DeviceBase::~DeviceBase() {
    CleanupDBus();
}

bool DeviceBase::InitializeDBus() {
    _dbusSkeleton = jivi_device_manager_device_skeleton_new();
    if (!_dbusSkeleton) {
        ERROR("Failed to create JiviDeviceManagerDevice skeleton");
        return false;
    }

    // 메서드 핸들러 연결
    g_signal_connect(_dbusSkeleton, "handle-get-info",
                     G_CALLBACK(OnHandleGetInfo), this);
    g_signal_connect(_dbusSkeleton, "handle-get-endpoint-id-path-list",
                     G_CALLBACK(OnHandleGetEndpointIdPathList), this);
    g_signal_connect(_dbusSkeleton, "handle-set-name",
                     G_CALLBACK(OnHandleSetName), this);
    g_signal_connect(_dbusSkeleton, "handle-get-name",
                     G_CALLBACK(OnHandleGetName), this);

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

void DeviceBase::CleanupDBus() {
    if (_dbusSkeleton) {
        LOG("Device DBus interface unexported at %s", _dbusObjectPath.c_str());
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton));
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
    }
}

// DBus 메서드 핸들러 구현
gboolean DeviceBase::OnHandleGetInfo(JiviDeviceManagerDevice* object,
                                 GDBusMethodInvocation* invocation,
                                 gpointer user_data) {
    auto* self = static_cast<DeviceBase*>(user_data);
    LOG("[DBus] GetInfo called for device: %s", self->_deviceId.c_str());

    Json::Value deviceInfoJson = self->GetDeviceInfoJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    std::string jsonStr = Json::writeString(writer, deviceInfoJson);

    jivi_device_manager_device_complete_get_info(object, invocation, jsonStr.c_str());
    return TRUE;
}

gboolean DeviceBase::OnHandleGetEndpointIdPathList(JiviDeviceManagerDevice* object,
                                               GDBusMethodInvocation* invocation,
                                               gpointer user_data) {
    auto* self = static_cast<DeviceBase*>(user_data);
    LOG("[DBus] GetEndpointIdPathList called for device: %s", self->_deviceId.c_str());

    std::map<std::string, std::string> endpointIdPathMap = self->GetEndpointIdPathMap();
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{ss}"));
    for (const auto& [endpointId, endpointPath] : endpointIdPathMap) {
        g_variant_builder_add(&builder, "{ss}", endpointId.c_str(), endpointPath.c_str());
    }
    GVariant* variant = g_variant_builder_end(&builder);
    jivi_device_manager_device_complete_get_endpoint_id_path_list(object, invocation, variant);
    return TRUE;
}

dbus::ResultCode DeviceBase::SetName(const std::string& deviceName) {
    if (_deviceName != deviceName) {
        _deviceName = deviceName;
        DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(_deviceId, deviceName);
        // DeviceManager의 _deviceIdNameMap도 동기화
        ControllerBase::UpdateDeviceName(_deviceId, deviceName);
        EmitNameChanged(deviceName);
        LOG("Device name updated: %s -> %s", _deviceId.c_str(), deviceName.c_str());
    }
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode DeviceBase::GetName(std::string& deviceName) const {
    deviceName = _deviceName;
    return dbus::ResultCode::SUCCESS;
}

void DeviceBase::EmitNameChanged(const std::string& deviceName) {
    if (_dbusSkeleton) {
        jivi_device_manager_device_emit_name_changed(
            JIVI_DEVICE_MANAGER_DEVICE(_dbusSkeleton), deviceName.c_str());
    }
}

gboolean DeviceBase::OnHandleSetName(JiviDeviceManagerDevice* object,
                                     GDBusMethodInvocation* invocation,
                                     const gchar* arg_deviceName,
                                     gpointer user_data) {
    auto* self = static_cast<DeviceBase*>(user_data);
    LOG("[DBus] SetName called for device: %s, name: %s", self->_deviceId.c_str(), arg_deviceName ? arg_deviceName : "null");

    dbus::ResultCode result = self->SetName(std::string(arg_deviceName ? arg_deviceName : ""));
    jivi_device_manager_device_complete_set_name(object, invocation, static_cast<gint>(result));
    return TRUE;
}

gboolean DeviceBase::OnHandleGetName(JiviDeviceManagerDevice* object,
                                    GDBusMethodInvocation* invocation,
                                    gpointer user_data) {
    auto* self = static_cast<DeviceBase*>(user_data);
    LOG("[DBus] GetName called for device: %s", self->_deviceId.c_str());

    std::string deviceName;
    dbus::ResultCode result = self->GetName(deviceName);
    jivi_device_manager_device_complete_get_name(object, invocation, deviceName.c_str(), static_cast<gint>(result));
    return TRUE;
}

