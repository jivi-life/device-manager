#include "dbus/DBusReceiver.h"
#include "dbus/DBusSender.h"
#include <atomic>
#include <csignal>
#include "util/log.h"
#include "adapter/MqttAdapter.h"

// FOR TEST : 시그널 핸들러 설정
std::atomic<bool> g_running{true};  
void signalHandler(int signal) {
    g_running = false;
}

int main() {
    LOG("Starting Device Manager.");

    // FOR TEST : 시그널 핸들러 설정
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    // D-Bus 연결 설정
    sdbus::ServiceName serviceName{"com.jibi.DeviceManager"};
    auto connection = sdbus::createSessionBusConnection(serviceName);
    auto object = sdbus::createObject(*connection, sdbus::ObjectPath("/com/jibi/DeviceManager"));

    DBusSender dbusSender(*object);
    DBusReceiver dbusReceiver(*object);
    MqttAdapter mqttAdapter("tcp://localhost:1883", "DeviceManager");
    mqttAdapter.connect();
    mqttAdapter.subscribe("zigbee2mqtt/bridge/devices");
    mqttAdapter.subscribe("zigbee2mqtt/bridge/response/permit_join");
    mqttAdapter.subscribe("zigbee2mqtt/bridge/response/device/remove");
    mqttAdapter.subscribe("zigbee2mqtt/#");
    // 이벤트 루프 시작
    connection->enterEventLoopAsync();

    // 프로그램이 시그널을 받을 때까지 실행
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // 정리
    LOG("Shutting down Device Manager...");
    connection->leaveEventLoop();

    return 0;
}