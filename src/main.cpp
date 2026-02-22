#include <atomic>
#include <csignal>
#include "shared_core/common/util/log.h"
#include "DeviceManager.h"
#include <sdbus-c++/sdbus-c++.h>
#include <systemd/sd-daemon.h>

static sdbus::IConnection* g_connection = nullptr;

// 시그널 핸들러: SIGINT/SIGTERM 시 이벤트 루프 종료
void signalHandler(int signal) {
    LOG("Received signal %d. shutdown...", signal);
    if (g_connection) {
        g_connection->leaveEventLoop();
    }
}

int main() {
    LOG("Starting Device Manager.");

    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    // D-Bus(sdbus) 세션 버스 연결
    auto connection = sdbus::createSessionBusConnection();
    if (!connection) {
        ERROR("Failed to connect to D-Bus");
        return 1;
    }

    // D-Bus 버스 이름 등록
    connection->requestName(sdbus::ServiceName("com.jivi.DeviceManager"));

    g_connection = connection.get();
    // DeviceManager 초기화 (DBus 인터페이스 자체적으로 관리)
    DeviceManager deviceManager(*connection);

    // systemd에 서비스 준비 완료 알림. 이 명령 이후 다른 프로그램이 실행됨.
    LOG("Device Manager DBus setup completed. Notifying systemd...");
    sd_notify(0, "READY=1");

    // 메인 루프 (sdbus 이벤트 루프)
    connection->enterEventLoop();

    LOG("Shutting down Device Manager...");
    g_connection = nullptr;
    return 0;
}
