#include "dbus/DBusReceiver.h"

DBusReceiver::DBusReceiver(GDBusConnection* connection, DeviceManager* deviceManager)
    : _connection(connection), _skeleton(nullptr), _registration_id(0), _deviceManager(deviceManager) {}

DBusReceiver::~DBusReceiver() {
    stop();
}

bool DBusReceiver::init() {
    _skeleton = device_manager_method_skeleton_new();

    g_signal_connect(_skeleton, "handle-get-device-id-name-list", G_CALLBACK(DBusReceiver::handle_get_device_id_name_list), this);
    g_signal_connect(_skeleton, "handle-get-device-info", G_CALLBACK(DBusReceiver::handle_get_device_info), this);
    g_signal_connect(_skeleton, "handle-request-set-device", G_CALLBACK(DBusReceiver::handle_request_set_device), this);
    g_signal_connect(_skeleton, "handle-request-device-remove", G_CALLBACK(DBusReceiver::handle_request_device_remove), this);
    g_signal_connect(_skeleton, "handle-request-set-device-name", G_CALLBACK(DBusReceiver::handle_request_set_device_name), this);
    g_signal_connect(_skeleton, "handle-request-zigbee-permit-join", G_CALLBACK(DBusReceiver::handle_request_zigbee_permit_join), this);
    g_signal_connect(_skeleton, "handle-request-zigbee-permit-join-stop", G_CALLBACK(DBusReceiver::handle_request_zigbee_permit_join_stop), this);
    g_signal_connect(_skeleton, "handle-request-matter-permit-join", G_CALLBACK(DBusReceiver::handle_request_matter_permit_join), this);
    g_signal_connect(_skeleton, "handle-request-matter-permit-join-stop", G_CALLBACK(DBusReceiver::handle_request_matter_permit_join_stop), this);

    GError* error = nullptr;
    _registration_id = g_dbus_interface_skeleton_export(
        G_DBUS_INTERFACE_SKELETON(_skeleton),
        _connection,
        "/com/jibi/DeviceManager",
        &error
    );

    if (_registration_id == 0) {
        ERROR("Failed to export DBus interface: %s", error->message);
        g_error_free(error);
        return false;
    }

    return true;
}

void DBusReceiver::stop() {
    if (_skeleton) {
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_skeleton));
        g_object_unref(_skeleton);
        _skeleton = nullptr;
    }
}

gboolean DBusReceiver::handle_get_device_id_name_list(DeviceManagerMethod* object,
                                                     GDBusMethodInvocation* invocation,
                                                     gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] GetDeviceIdNameList called");
    std::map<std::string, std::string> deviceIdNameMap = self->_deviceManager->getDeviceIdNameMap();
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{ss}"));
    for (const auto& pair : deviceIdNameMap) {
        g_variant_builder_add(&builder, "{ss}", pair.first.c_str(), pair.second.c_str());
    }
    GVariant* variant = g_variant_builder_end(&builder);
    device_manager_method_complete_get_device_id_name_list(object, invocation, variant);
    return TRUE;
}

gboolean DBusReceiver::handle_get_device_info(DeviceManagerMethod* object,
                                              GDBusMethodInvocation* invocation,
                                              const gchar* deviceIdOrName,
                                              gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] GetDeviceInfo called with: %s", deviceIdOrName);

    // 예시 JSON 응답
    const gchar* json = self->_deviceManager->getDeviceInfoJson(deviceIdOrName).dump().c_str();
    device_manager_method_complete_get_device_info(object, invocation, json);
    return TRUE;
}

gboolean DBusReceiver::handle_request_set_device(DeviceManagerMethod* object,
                                                 GDBusMethodInvocation* invocation,
                                                 const gchar* deviceIdOrName,
                                                 const gchar* requestJson,
                                                 gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestSetDevice called with: %s, %s", deviceIdOrName, requestJson);

    int32_t resultCode = self->_deviceManager->requestSetDevice(std::string(deviceIdOrName), std::string(requestJson));
    device_manager_method_complete_request_set_device(object, invocation, resultCode);
    return TRUE;
}

gboolean DBusReceiver::handle_request_device_remove(DeviceManagerMethod* object,
                                                    GDBusMethodInvocation* invocation,
                                                    const gchar* deviceIdOrName,
                                                    gboolean forceRemove,
                                                    gboolean block,
                                                    gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestDeviceRemove called with: %s, %d, %d", deviceIdOrName, forceRemove, block);

    int32_t resultCode = self->_deviceManager->removeDevice(std::string(deviceIdOrName), forceRemove, block);
    device_manager_method_complete_request_device_remove(object, invocation, resultCode);
    return TRUE;
}

gboolean DBusReceiver::handle_request_set_device_name(DeviceManagerMethod* object,
                                                      GDBusMethodInvocation* invocation,
                                                      const gchar* deviceId,
                                                      const gchar* deviceName,
                                                      gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestSetDeviceName called with: %s, %s", deviceId, deviceName);

    int32_t resultCode = self->_deviceManager->setDeviceName(std::string(deviceId), std::string(deviceName));
    device_manager_method_complete_request_set_device_name(object, invocation, resultCode);
    return TRUE;
}

gboolean DBusReceiver::handle_request_zigbee_permit_join(DeviceManagerMethod* object,
                                                        GDBusMethodInvocation* invocation,
                                                        gint time,
                                                        gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestZigbeePermitJoin called with: %d", time);

    int32_t resultCode = self->_deviceManager->startZigbeePermitJoin(time);
    device_manager_method_complete_request_zigbee_permit_join(object, invocation, resultCode);
    return TRUE;
}

gboolean DBusReceiver::handle_request_zigbee_permit_join_stop(DeviceManagerMethod* object,
                                                              GDBusMethodInvocation* invocation,
                                                              gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestZigbeePermitJoinStop called");

    int32_t resultCode = self->_deviceManager->stopZigbeePermitJoin();
    device_manager_method_complete_request_zigbee_permit_join_stop(object, invocation, resultCode);
    return TRUE;
}

gboolean DBusReceiver::handle_request_matter_permit_join(DeviceManagerMethod* object,
                                                        GDBusMethodInvocation* invocation,
                                                        gint time,
                                                        gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestMatterPermitJoin called with: %d", time);

    int32_t resultCode = self->_deviceManager->startMatterPermitJoin(time);
    device_manager_method_complete_request_matter_permit_join(object, invocation, resultCode);
    return TRUE;
}

gboolean DBusReceiver::handle_request_matter_permit_join_stop(DeviceManagerMethod* object,
                                                              GDBusMethodInvocation* invocation,
                                                              gpointer user_data) {
    auto* self = static_cast<DBusReceiver*>(user_data);

    LOG("[DBus] RequestMatterPermitJoinStop called");

    int32_t resultCode = self->_deviceManager->stopMatterPermitJoin();
    device_manager_method_complete_request_matter_permit_join_stop(object, invocation, resultCode);
    return TRUE;
}