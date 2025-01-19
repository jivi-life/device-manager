#ifndef MQTTADAPTER_H
#define MQTTADAPTER_H

#include <mqtt/async_client.h>
#include <string>
#include <functional>
#include <map>
#include <set>
#include <queue>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <tuple>
#include "util/log.h"

class MqttAdapter : public virtual mqtt::callback {
public:
    using MqttCallback = std::function<void(const std::string& topic, const std::string& message)>;

    // 싱글톤 인스턴스 접근 메서드
    static MqttAdapter& getInstance() {
        static MqttAdapter instance("tcp://localhost:1883", "DeviceManager");
        return instance;
    }
    ~MqttAdapter();
    // 복사 및 할당 방지
    MqttAdapter(const MqttAdapter&) = delete;
    MqttAdapter& operator=(const MqttAdapter&) = delete;

    void connect();
    void publish(const std::string& topic, const std::string& message, int qos = 1, bool retained = false);
    void registerCallback(const std::string& topic, MqttCallback callback);
    void addCallbackDeviceList(const std::string& deviceFriendlyName);
    void removeCallbackDeviceList(const std::string& deviceFriendlyName);

private:
    MqttAdapter(const std::string& brokerAddress, const std::string& clientId);
    void subscribe(const std::string& topic, int qos = 1);
    void disconnect();

    std::string _brokerAddress;
    std::string _clientId;
    mqtt::async_client _client;
    mqtt::connect_options _connectOptions;
    std::map<std::string, MqttCallback> _topicCallbacks;
    std::set<std::string> _deviceIdCallbacks;
    std::queue<std::tuple<std::string, std::string, int, bool>> _messageQueue;
    std::mutex _queueMutex;
    bool _threadRunning;
    std::thread _publishThread;
    std::condition_variable _conditionVariable;
    
    void processPublishQueue();

    // mqtt::callback override
    void message_arrived(mqtt::const_message_ptr msg) override;
};

#endif // MQTTADAPTER_H
