#include "dbus/DBusReceiver.h"
#include "dbus/DBusSender.h"
#include <atomic>
#include <csignal>
#include "util/log.h"
#include "adapter/MqttAdapter.h"
#include "DeviceManager.h"
#include <gio/gio.h>

GMainLoop *loop = nullptr;
// FOR TEST : 시그널 핸들러 설정
void signalHandler(int signal) {
    LOG("Received signal %d. shutdown...", signal);
    g_main_loop_quit(loop);  // GMainLoop 종료 추가
};

int main() {
    LOG("Starting Device Manager.");

    // FOR TEST : 시그널 핸들러 설정
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    // D-Bus 연결 설정
    GError *error = NULL;
    GDBusConnection *connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    if (error != NULL) {
        ERROR("Failed to connect to D-Bus: %s", error->message);
        g_error_free(error);
        return 1;
    }

    // D-Bus 객체 등록
    g_bus_own_name_on_connection(connection, "com.jibi.DeviceManager",
                               G_BUS_NAME_OWNER_FLAGS_NONE, NULL, NULL, NULL, NULL);

    // DBusSender와 DBusReceiver 초기화
    DBusSender::getInstance().initialize(connection, "/com/jibi/DeviceManager");
    DeviceManager deviceManager;
    DBusReceiver *dbusReceiver = new DBusReceiver(connection, &deviceManager);
    deviceManager.init();
    dbusReceiver->init();

    // 메인 루프 시작
    loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);
    
    // 정리
    LOG("Shutting down Device Manager...");
    if (dbusReceiver) {
        g_object_unref(dbusReceiver);
    }
    if (connection && G_IS_OBJECT(connection)) {
        g_object_unref(connection);
    }
    if (loop) {
        g_main_loop_unref(loop);
        loop = nullptr;
    }
    return 0;
}