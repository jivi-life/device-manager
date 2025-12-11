#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include <gio/gio.h>
#include "dbus/dbus_devicemanager_device.h"
#include "common/dbus/dbus_defs.h"
#include <json/json.h>

#define DEVICE_DBUS_PATH_PREFIX "/com/jivi/DeviceManager/Device/"

class Device {
public:
    Device(GDBusConnection* connection, const std::string& deviceId);
    virtual ~Device();
    virtual dbus::ResultCode RequestSet(const std::string& requestJson) = 0;

    // getter
    std::string GetDeviceId() const {
        return _deviceId;
    }
    std::string GetProtocolType() const {
        return _protocolType;
    }
    std::string GetDbusObjectPath() const {
        return _dbusObjectPath;
    }
    virtual Json::Value GetDeviceInfoJson() const = 0;
    virtual Json::Value GetDeviceStateJson() const = 0;

    // DBus 시그널 emit
    void EmitStateNotify(const std::string& stateJson);
    void EmitStateChanged(const std::string& stateJson);
    void EmitInfoUpdated(const std::string& infoJson);

protected:
    std::string _deviceId; // 고정값. 디바이스 고유 식별자.
    std::string _protocolType; // 고정값. "Zigbee", "Matter" 둘 중 하나.

    // DBus
    GDBusConnection* _connection;
    JiviDeviceManagerDevice* _dbusSkeleton;
    std::string _dbusObjectPath;

    bool InitializeDBus();
    void CleanupDBus();

private:
    // DBus 메서드 핸들러
    static gboolean OnHandleGetInfo(JiviDeviceManagerDevice* object,
                                    GDBusMethodInvocation* invocation,
                                    gpointer user_data);
    static gboolean OnHandleGetState(JiviDeviceManagerDevice* object,
                                     GDBusMethodInvocation* invocation,
                                     gpointer user_data);
    static gboolean OnHandleSetState(JiviDeviceManagerDevice* object,
                                     GDBusMethodInvocation* invocation,
                                     const gchar* stateJson,
                                     gpointer user_data);
};
