#include <atomic>
#include <csignal>
#include <cstdlib>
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
    DeviceManager deviceManager;

    jivi::service::dm::DeviceManagerService svc(server, deviceManager);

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
