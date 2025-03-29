#pragma once

#include <gio/gio.h>
#include "dbus/gdbus-codegen-signal.h"
#include <string>
#include "util/log.h"

class DBusSender {
public:
    static DBusSender& getInstance();
    bool initialize(GDBusConnection* connection, const char* object_path);
    
    void EmitDeviceAdded(const std::string& deviceInfoJson);
    void EmitDeviceInfoUpdated(const std::string& deviceInfoJson);
    void EmitDeviceRemoved(const std::string& deviceId);
    void EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName);
    void EmitDeviceStateNotify(const std::string& deviceId, const std::string& deviceStateJson);
    void EmitDeviceStateChanged(const std::string& deviceId, const std::string& deviceStateJson);
    void EmitZigbeePermitJoinCountdown(const int32_t& permitJoinCountdownSec);
    void EmitMatterPermitJoinCountdown(const int32_t& permitJoinCountdownSec);
    void EmitZigbeeStateChanged(const bool& state);
    void EmitMatterStateChanged(const bool& state);

private:
    DBusSender();
    ~DBusSender();
    DBusSender(const DBusSender&);
    DBusSender& operator=(const DBusSender&);

    DeviceManagerSignal* _skeleton;
    bool _initialized;
};