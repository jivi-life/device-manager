#include <atomic>
#include <csignal>
#include <cstdlib>
#include <memory>
#include <exception>
#include "jivi_core/common/util/log.h"
#include "jivi_core/http/HttpServer.h"
#include "jivi_core/service/devicemanager/DeviceManagerService.h"
#include "controller/ControllerBase.h"
#include "DeviceManager.h"
#include <systemd/sd-daemon.h>

static std::atomic<bool> g_running{true};

void signalHandler(int signal) {
    LOG("Received signal %d. Shutting down...", signal);
    g_running.store(false);
}

int main() {
    LOG("Starting Device Manager (HTTP mode).");

    signal(SIGINT,  signalHandler);
    signal(SIGTERM, signalHandler);

    const char* portEnv = std::getenv("JIVI_DM_PORT");
    int port = portEnv ? std::atoi(portEnv) : 8095;

    jivi::http::HttpServer server("127.0.0.1", port);

    // MQTT 연결 실패나 ObjectBox 초기화 실패로 생성이 던질 수 있다. 둘 다 계속 실행하면 안 되는
    // 상태이므로 종료한다. sd_notify(READY=1) 이전이라 systemd 가 시작 실패로 보고 재시작한다.
    std::unique_ptr<DeviceManager> deviceManager;
    try {
        deviceManager = std::make_unique<DeviceManager>();
    } catch (const std::exception& e) {
        ERROR("Fatal: DeviceManager initialization failed: %s", e.what());
        return EXIT_FAILURE;
    }

    jivi::service::dm::DeviceManagerService svc(server, *deviceManager);

    // DeviceBase / ControllerBase 에서 SSE 이벤트를 브로드캐스트할 수 있도록 주입
    ControllerBase::SetBroadcaster(&svc.Events());

    server.Start();
    LOG("Device Manager HTTP server listening on port %d", port);

    sd_notify(0, "READY=1");

    while (g_running.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    LOG("Shutting down Device Manager...");
    server.Stop();
    return 0;
}
