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
#include <cstdint>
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

    // 재시도를 모두 소진하면 std::runtime_error. 최초 연결이 실패하면
    // automatic_reconnect 가 무장되지 않아 영구히 수신·발신 불가 상태가 되므로 즉시 실패시킨다.
    void connect();
    void publish(const std::string& topic, const std::string& message, int qos = 1, bool retained = false);
    std::future<std::string> publishWithTransactionResponse(const std::string& topic, const nlohmann::json& message, int qos = 1, bool retained = false);
    std::future<std::string> publishWithSetResponse(const std::string& topic, const nlohmann::json& message, int qos = 1, bool retained = false);
    void registerCallback(const std::string& topic, MqttCallback callback);
    void addDeviceStateCallbackList(const std::string& deviceFriendlyName);
    void removeDeviceStateCallbackList(const std::string& deviceFriendlyName);

private:
    MqttAdapter(const std::string& brokerAddress, const std::string& clientId);

    // 구독은 시작 시 1회가 아니라 세션마다 수립해야 하는 상태다. clean_session(true) 이므로
    // 재연결하면 브로커 측 구독이 전부 사라진다. 따라서 connected() 가 구독의 단일 진입점이다.
    static constexpr const char* kZigbeeWildcardTopic = "zigbee2mqtt/#";
    static constexpr int         kZigbeeWildcardQos   = 1;

    // token->wait() 금지. connected() 는 SUBACK 을 배달할 그 스레드에서 호출되므로 자기 대기가 된다.
    void subscribeNoWait(const std::string& topic, int qos);
    void disconnect();

    // 세션 수립 횟수. 재구독이 몇 번 일어났는지 로그로 추적하는 용도.
    std::atomic<uint64_t> _sessionCount{0};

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
    // paho 가 C 콜백 스레드에서 예외 장벽 없이 호출하므로 구현부는 예외를 밖으로 내보내지 않는다.
    void connected(const std::string& cause) override;
    void connection_lost(const std::string& cause) override;
    void message_arrived(mqtt::const_message_ptr msg) override;

    void errorCheckAndPrintLog(const std::string& topic, const std::string& message);
};
