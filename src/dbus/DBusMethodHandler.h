#pragma once

#include <gio/gio.h>
#include "dbus/gdbus-codegen-method.h"
#include <vector>
#include <string>
#include <iostream>
#include "common/util/log.h"
#include "util/json.h"
#include "json/json.h"
#include "common/dbus/dbus_defs.h"
#include "DeviceManager.h"
class DBusMethodHandler
{
public:
    explicit DBusMethodHandler(GDBusConnection* connection, DeviceManager* deviceManager);
    ~DBusMethodHandler();

    bool Initialize();
    void Stop();

private:
    GDBusConnection* _connection;
    DeviceManagerMethod* _skeleton;
    guint _registration_id;
    DeviceManager* _deviceManager;

    static gboolean handle_get_device_id_name_list(DeviceManagerMethod* object,
                                                   GDBusMethodInvocation* invocation,
                                                   gpointer user_data);

    static gboolean handle_get_device_info(DeviceManagerMethod* object,
                                           GDBusMethodInvocation* invocation,
                                           const gchar* deviceIdOrName,
                                           gpointer user_data);

    static gboolean handle_get_device_state(DeviceManagerMethod* object,
                                           GDBusMethodInvocation* invocation,
                                           const gchar* deviceIdOrName,
                                           gpointer user_data);

    static gboolean handle_request_device_remove(DeviceManagerMethod* object,
                                                 GDBusMethodInvocation* invocation,
                                                 const gchar* deviceIdOrName,
                                                 gboolean forceRemove,
                                                 gboolean block,
                                                 gpointer user_data);

    static gboolean handle_request_set_device(DeviceManagerMethod* object,
                                      GDBusMethodInvocation* invocation,
                                      const gchar* deviceIdOrName,
                                      const gchar* setCommandJson,
                                      gpointer user_data);

    static gboolean handle_request_set_device_name(DeviceManagerMethod* object,
                                                   GDBusMethodInvocation* invocation,
                                                   const gchar* deviceId,
                                                   const gchar* deviceName,
                                                   gpointer user_data);
                                                   
    static gboolean handle_request_zigbee_permit_join(DeviceManagerMethod* object,
                                                       GDBusMethodInvocation* invocation,
                                                       gint time,
                                                       gpointer user_data);

    static gboolean handle_request_zigbee_permit_join_stop(DeviceManagerMethod* object,
                                                            GDBusMethodInvocation* invocation,
                                                            gpointer user_data);

    static gboolean handle_request_matter_pairing(DeviceManagerMethod* object,
                                                      GDBusMethodInvocation* invocation,
                                                      const gchar* setupPayload,
                                                      gpointer user_data);
                                                      
    static gboolean handle_request_matter_pairing_stop(DeviceManagerMethod* object,
                                                            GDBusMethodInvocation* invocation,
                                                            gpointer user_data);
};