#include "dbus/DBusMethodHandler.h"
#include "dbus/DBusSignalEmitter.h"
#include <atomic>
#include <csignal>
#include "common/util/log.h"
#include "DeviceManager.h"
#include <gio/gio.h>
#include <systemd/sd-daemon.h>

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
    g_bus_own_name_on_connection(connection, "com.jivi.DeviceManager",
                               G_BUS_NAME_OWNER_FLAGS_NONE, NULL, NULL, NULL, NULL);

    // DBusSender와 DBusMethodHandler 초기화
    DBusSignalEmitter::GetInstance().Initialize(connection, "/com/jivi/DeviceManager");
    DeviceManager deviceManager;
    DBusMethodHandler *dbusReceiver = new DBusMethodHandler(connection, &deviceManager);
    dbusReceiver->Initialize();

    // systemd에 서비스 준비 완료 알림. 이 명령 이후 다른 프로그램이 실행됨.
    LOG("Device Manager DBus setup completed. Notifying systemd...");
    sd_notify(0, "READY=1");

    // 메인 루프 시작
    loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);
    
    // 정리
    LOG("Shutting down Device Manager...");
    if (dbusReceiver) {
        delete dbusReceiver;
        dbusReceiver = nullptr;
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