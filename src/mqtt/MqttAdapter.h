#pragma once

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
#include <atomic>
#include <future>
#include <chrono>
#include <cstdlib>
#include "jivi_core/common/util/log.h"
#include <nlohmann/json.hpp>

class MqttAdapter : public virtual mqtt::callback {
public:
    using MqttCallback = std::function<void(const std::string& topic, const std::string& message)>;

    // 싱글톤 인스턴스 접근 메서드
    static MqttAdapter& GetInstance() {
        static MqttAdapter instance("tcp://localhost:1883", "DeviceManager");
        return instance;
    }
    ~MqttAdapter();
    // 복사 및 할당 방지
    MqttAdapter(const MqttAdapter&) = delete;
    MqttAdapter& operator=(const MqttAdapter&) = delete;

    void connect();
    void publish(const std::string& topic, const std::string& message, int qos = 1, bool retained = false);
    std::future<std::string> publishWithTransactionResponse(const std::string& topic, const nlohmann::json& message, int qos = 1, bool retained = false);
    std::future<std::string> publishWithSetResponse(const std::string& topic, const nlohmann::json& message, int qos = 1, bool retained = false);
    void registerCallback(const std::string& topic, MqttCallback callback);
    void addDeviceStateCallbackList(const std::string& deviceFriendlyName);
    void removeDeviceStateCallbackList(const std::string& deviceFriendlyName);

private:
    MqttAdapter(const std::string& brokerAddress, const std::string& clientId);
    void subscribe(const std::string& topic, int qos = 1);
    void disconnect();

    std::string _brokerAddress;
    std::string _clientId;
    mqtt::async_client _client;
    mqtt::connect_options _connectOptions;
    std::map<std::string, MqttCallback> _topicCallbacks;
    std::set<std::string> _deviceStateCallbacks; // 디바이스 상태 수신용 topic List
    std::queue<std::tuple<std::string, std::string, int, bool>> _messageQueue;
    std::mutex _queueMutex;
    std::atomic<bool> _threadRunning{true};
    std::thread _publishThread;
    std::condition_variable _conditionVariable;

    /* Request-Response 판단을 transaction 값으로 가능함.
     * 'zigbee2mqtt/bridge/request/' 로 시작하는 topic만 가능.
     * 'zigbee2mqtt/bridge/response/' 으로 시작하는 응답을 받음.
    */
    // 요청 시 사용할 변수들
    struct PendingTransaction {
        std::promise<std::string> promise;
        std::chrono::steady_clock::time_point expireTime;
    };
    std::map<std::string, PendingTransaction> _requestTransactionMap; // key: transaction value, value: promise + expireTime
    std::mutex _requestTransactionMutex;
    std::condition_variable _timeoutCondition;
    std::atomic<uint64_t> _requestTransactionId{0};
    std::thread _timeoutThread;

    std::string generateTransactionId();
    std::future<std::string> addRequestTransaction(const std::string& key);
    void checkRequestTransaction(const std::string& topic, const std::string& message);
    void processPublishQueue();
    void processTimeoutQueue();  // 타임아웃 처리 전용 스레드

    // mqtt::callback override
    void message_arrived(mqtt::const_message_ptr msg) override;

    void errorCheckAndPrintLog(const std::string& topic, const std::string& message);
};
