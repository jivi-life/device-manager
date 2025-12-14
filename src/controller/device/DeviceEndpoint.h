#pragma once

#include <functional>
#include <memory>
#include <string>
#include <map>

#include <gio/gio.h>
#include <json/json.h>

#include "dbus/dbus_devicemanager_endpoint.h"
#include "common/dbus/dbus_defs.h"
#include "controller/device/expose/ZigbeeExpose.h"
#include "mqtt/MqttAdapter.h"

class DeviceEndpoint {
public:
    using GetStateCallback = std::function<Json::Value()>;

    DeviceEndpoint(GDBusConnection* connection,
                   const std::string& objectPath,
                   const std::string& endpointId,
                   const std::string& deviceId,
                   std::map<std::string, std::shared_ptr<ZigbeeExpose>> exposes,
                   GetStateCallback getState);
    ~DeviceEndpoint();

    std::string GetEndpointId() const { return _endpointId; }
    std::string GetDbusObjectPath() const { return _dbusObjectPath; }

    void EmitStateNotify(const std::string& stateJson);
    void EmitStateChanged(const std::string& stateJson);

    // State 업데이트를 위한 메서드
    void UpdateState(const Json::Value& stateJson);
    bool HasProperty(const std::string& property) const;
    
    // DBus 메서드에서 사용할 JSON 생성 메서드
    Json::Value GetInfoJson() const;

    // Endpoint name 관련 메서드
    dbus::ResultCode SetName(const std::string& endpointName);
    dbus::ResultCode GetName(std::string& endpointName) const;
    void EmitNameChanged(const std::string& endpointName);

private:
    bool InitializeDBus();
    void CleanupDBus();

    Json::Value GetStateJson() const;
    int32_t SetState(const std::string& requestJson);

    static gboolean OnHandleGetInfo(JiviDeviceManagerEndpoint* object,
                                    GDBusMethodInvocation* invocation,
                                    gpointer user_data);
    static gboolean OnHandleGetState(JiviDeviceManagerEndpoint* object,
                                     GDBusMethodInvocation* invocation,
                                     gpointer user_data);
    static gboolean OnHandleSetState(JiviDeviceManagerEndpoint* object,
                                     GDBusMethodInvocation* invocation,
                                     const gchar* stateJson,
                                     gpointer user_data);
    static gboolean OnHandleSetName(JiviDeviceManagerEndpoint* object,
                                    GDBusMethodInvocation* invocation,
                                    const gchar* arg_deviceName,
                                    gpointer user_data);
    static gboolean OnHandleGetName(JiviDeviceManagerEndpoint* object,
                                    GDBusMethodInvocation* invocation,
                                    gpointer user_data);

    GDBusConnection* _connection;
    JiviDeviceManagerEndpoint* _dbusSkeleton;
    std::string _dbusObjectPath;
    std::string _endpointId;
    std::string _deviceId;
    std::string _endpointName; // 사용자가 설정한 엔드포인트 이름

    std::map<std::string, std::shared_ptr<ZigbeeExpose>> _exposes;
    GetStateCallback _getState;

    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
};


