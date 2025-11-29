#pragma once

#include <gio/gio.h>
#include "dbus/gdbus-codegen-signal.h"
#include <string>
#include "common/util/log.h"

class DBusSignalEmitter {
public:
    static DBusSignalEmitter& GetInstance();
    bool Initialize(GDBusConnection* connection, const char* object_path);
    
    void EmitDeviceAdded(const std::string& deviceInfoJson);
    void EmitDeviceInfoUpdated(const std::string& deviceInfoJson);
    void EmitDeviceRemoved(const std::string& deviceId);
    void EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName);
    void EmitDeviceStateNotify(const std::string& deviceId, const std::string& deviceStateJson);
    void EmitDeviceStateChanged(const std::string& deviceId, const std::string& deviceStateJson);
    void EmitZigbeePermitJoinCountdown(const int32_t& permitJoinCountdownSec);
    void EmitMatterPairingCountdown(const int32_t& pairingCountdownSec);
    void EmitZigbeeStateChanged(const bool& state);
    void EmitMatterStateChanged(const bool& state);

private:
    DBusSignalEmitter();
    ~DBusSignalEmitter();
    DBusSignalEmitter(const DBusSignalEmitter&);
    DBusSignalEmitter& operator=(const DBusSignalEmitter&);

    DeviceManagerSignal* _skeleton;
    bool _initialized;
};