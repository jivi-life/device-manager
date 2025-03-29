#include "dbus/DBusSender.h"

static DBusSender* g_instance = nullptr;

DBusSender& DBusSender::getInstance() {
    static DBusSender instance;
    return instance;
}

DBusSender::DBusSender() : _skeleton(nullptr), _initialized(false) {}

DBusSender::~DBusSender() {
    if (_skeleton) {
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_skeleton));
        g_object_unref(_skeleton);
        _skeleton = nullptr;
    }
    _initialized = false;
}

bool DBusSender::initialize(GDBusConnection* connection, const char* object_path) {
    if (_initialized)
        return true;

    _skeleton = device_manager_signal_skeleton_new();
    if (!_skeleton) {
        ERROR("Failed to create DeviceManagerSignalSkeleton.");
        return false;
    }

    GError* error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(_skeleton), connection, object_path, &error)) {
        ERROR("Failed to export DBus object: %s", error->message);
        g_clear_error(&error);
        g_object_unref(_skeleton);
        _skeleton = nullptr;
        return false;
    }

    _initialized = true;
    return true;
}

void DBusSender::EmitDeviceAdded(const std::string& deviceInfoJson) {
    LOG("EmitDeviceAdded: %s", deviceInfoJson.c_str());
    device_manager_signal_emit_device_added(DEVICE_MANAGER_SIGNAL(_skeleton), deviceInfoJson.c_str());
}
void DBusSender::EmitDeviceInfoUpdated(const std::string& deviceInfoJson) {
    LOG("EmitDeviceInfoUpdated: %s", deviceInfoJson.c_str());
    device_manager_signal_emit_device_info_updated(DEVICE_MANAGER_SIGNAL(_skeleton), deviceInfoJson.c_str());
}
void DBusSender::EmitDeviceRemoved(const std::string& deviceId) {
    LOG("EmitDeviceRemoved: %s", deviceId.c_str());
    device_manager_signal_emit_device_removed(DEVICE_MANAGER_SIGNAL(_skeleton), deviceId.c_str());
}
void DBusSender::EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName) {
    LOG("EmitDeviceRenamed: %s, %s", deviceId.c_str(), deviceName.c_str());
    device_manager_signal_emit_device_renamed(DEVICE_MANAGER_SIGNAL(_skeleton), deviceId.c_str(), deviceName.c_str());
}
void DBusSender::EmitDeviceStateNotify(const std::string& deviceId, const std::string& deviceStateJson) {
    LOG("EmitDeviceStateNotify: %s, %s", deviceId.c_str(), deviceStateJson.c_str());
    device_manager_signal_emit_device_state_notify(DEVICE_MANAGER_SIGNAL(_skeleton), deviceId.c_str(), deviceStateJson.c_str());
}
void DBusSender::EmitDeviceStateChanged(const std::string& deviceId, const std::string& deviceStateJson) {
    LOG("EmitDeviceStateChanged: %s, %s", deviceId.c_str(), deviceStateJson.c_str());
    device_manager_signal_emit_device_state_changed(DEVICE_MANAGER_SIGNAL(_skeleton), deviceId.c_str(), deviceStateJson.c_str());
}
void DBusSender::EmitZigbeePermitJoinCountdown(const int32_t& permitJoinCountdownSec) {
    LOG("EmitZigbeePermitJoinCountdown: %d", permitJoinCountdownSec);
    device_manager_signal_emit_zigbee_permit_join_countdown(DEVICE_MANAGER_SIGNAL(_skeleton), permitJoinCountdownSec);
}
void DBusSender::EmitMatterPermitJoinCountdown(const int32_t& permitJoinCountdownSec) {
    LOG("EmitMatterPermitJoinCountdown: %d", permitJoinCountdownSec);
    device_manager_signal_emit_matter_permit_join_countdown(DEVICE_MANAGER_SIGNAL(_skeleton), permitJoinCountdownSec);
}
void DBusSender::EmitZigbeeStateChanged(const bool& state) {
    LOG("EmitZigbeeStateChanged: %d", state);
    device_manager_signal_emit_zigbee_state_changed(DEVICE_MANAGER_SIGNAL(_skeleton), state);
}
void DBusSender::EmitMatterStateChanged(const bool& state) {
    LOG("EmitMatterStateChanged: %d", state);
    device_manager_signal_emit_matter_state_changed(DEVICE_MANAGER_SIGNAL(_skeleton), state);
}