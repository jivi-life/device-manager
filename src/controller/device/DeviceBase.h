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

class DeviceBase {
public:
    DeviceBase(GDBusConnection* connection, const std::string& deviceId);
    virtual ~DeviceBase();
    // Endpoint-only 구조로 전환됨. (Device 인터페이스에는 SetState가 없음)
    // 하위 호환/내부 호출을 위해 유지하되, 실제 제어는 Endpoint에서 처리한다.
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

    // endpointId -> endpointPath 목록 제공 (Device DBus method에서 사용)
    virtual std::map<std::string, std::string> GetEndpointIdPathMap() const {
        return {};
    }

    // Device name 관련 메서드
    dbus::ResultCode SetName(const std::string& deviceName);
    dbus::ResultCode GetName(std::string& deviceName) const;
    void EmitNameChanged(const std::string& deviceName);

protected:
    std::string _deviceId; // 고정값. 디바이스 고유 식별자.
    std::string _protocolType; // 고정값. "Zigbee", "Matter" 둘 중 하나.
    std::string _deviceName; // 사용자가 설정한 디바이스 이름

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
    static gboolean OnHandleGetEndpointIdPathList(JiviDeviceManagerDevice* object,
                                                  GDBusMethodInvocation* invocation,
                                                  gpointer user_data);
    static gboolean OnHandleSetName(JiviDeviceManagerDevice* object,
                                    GDBusMethodInvocation* invocation,
                                    const gchar* arg_deviceName,
                                    gpointer user_data);
    static gboolean OnHandleGetName(JiviDeviceManagerDevice* object,
                                    GDBusMethodInvocation* invocation,
                                    gpointer user_data);
};
