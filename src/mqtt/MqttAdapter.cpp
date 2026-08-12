#include "mqtt/MqttAdapter.h"
#include <stdexcept>

namespace {

// SUBSCRIBE 결과 로깅 전용. wait() 를 쓸 수 없으니 SUBACK 확인은 리스너로 한다.
class SubscribeListener : public virtual mqtt::iaction_listener {
public:
    void on_success(const mqtt::token& tok) override {
        auto topics = tok.get_topics();
        LOG("SUBACK ok (msgid: %d, topic: %s)", tok.get_message_id(),
            (topics && !topics->empty()) ? (*topics)[0].c_str() : "?");
    }
    // 여기가 찍히면 수신 경로가 죽은 것이다. 이번 장애의 직접 알람 지점.
    void on_failure(const mqtt::token& tok) override {
        ERROR("SUBSCRIBE FAILED (msgid: %d, rc: %d) - inbound MQTT is dead",
              tok.get_message_id(), tok.get_return_code());
    }
};

// 파일 스코프 static. main 진입 전에 생성되므로 main 중에 생성되는 MqttAdapter 싱글톤보다
// 늦게 파괴된다 = 종료 시 paho 가 pending SUBSCRIBE 를 실패 처리할 때까지 살아 있다.
SubscribeListener g_subscribeListener;

} // namespace

MqttAdapter::MqttAdapter(const std::string& brokerAddress, const std::string& clientId)
    : _brokerAddress(brokerAddress),
      _clientId(clientId),
      _client(brokerAddress, clientId),
      _connectOptions() {
    _connectOptions.set_clean_session(true);
    _connectOptions.set_automatic_reconnect(true);
    // 기본값 30초로는 3회 재시도가 90초를 넘겨 systemd 의 start timeout 에 먼저 걸린다.
    // localhost 브로커는 ms 단위로 붙으므로 5초로 충분하다.
    _connectOptions.set_connect_timeout(std::chrono::seconds(5));

    _client.set_callback(*this); // 클래스 자신을 콜백으로 설정
    _publishThread = std::thread(&MqttAdapter::processPublishQueue, this);
    _timeoutThread = std::thread(&MqttAdapter::processTimeoutQueue, this);
    LOG("MqttAdapter instance created with broker: %s", brokerAddress.c_str());
}

MqttAdapter::~MqttAdapter() {
    _threadRunning = false;
    
    // Publish 스레드 종료
    _conditionVariable.notify_one();
    if (_publishThread.joinable()) {
        _publishThread.join();
    }
    
    // Timeout 스레드 종료
    _timeoutCondition.notify_one();
    if (_timeoutThread.joinable()) {
        _timeoutThread.join();
    }
    
    // 남은 pending transaction들에 대해 타임아웃 응답 설정
    {
        std::lock_guard<std::mutex> lock(_requestTransactionMutex);
        for (auto& [key, pending] : _requestTransactionMap) {
            try {
                pending.promise.set_value(nlohmann::json{{"status", "shutdown"}}.dump());
            } catch (const std::exception& e) {
                WARN("Error setting shutdown response for key %s: %s", key.c_str(), e.what());
            }
        }
        _requestTransactionMap.clear();
    }
    
    disconnect();
    LOG("MqttAdapter instance destroyed");
}

void MqttAdapter::connect() {
    int retries = 3;
    while (retries > 0) {
        try {
            _client.connect(_connectOptions)->wait();
            LOG("Connected to MQTT broker: %s", _brokerAddress.c_str());
            // 구독은 connected() 가 담당한다. paho 는 최초 연결에서도 그 콜백을 호출한다.
            return;
        } catch (const mqtt::exception& e) {
            ERROR("Error connecting to broker: %s", e.what());
            retries--;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
    // 여기서 그냥 리턴하면 수신·발신 불가인데 HTTP 는 200 을 주는 '조용히 죽은 서비스'가 된다.
    throw std::runtime_error("MQTT broker unreachable after retries: " + _brokerAddress);
}

// 재연결마다 브로커 측 구독이 사라지므로 여기서 다시 구독한다. 최초 연결에서도 호출된다.
// paho 수신 스레드에서 mqttasync_mutex 를 잡은 채 불리므로 블로킹 작업을 하면 클라이언트 전체가 굳는다.
void MqttAdapter::connected(const std::string& cause) {
    try {
        LOG("MQTT session #%llu established (cause: %s). Re-subscribing",
            static_cast<unsigned long long>(++_sessionCount),
            cause.empty() ? "n/a" : cause.c_str());
        subscribeNoWait(kZigbeeWildcardTopic, kZigbeeWildcardQos);
    } catch (...) {
        ERROR("connected() handler failed");
    }
}

// 단절이 로그에 남지 않아 이번 장애가 2시간 반 동안 발견되지 않았다.
// 뒤따르는 session established 가 없는 connection_lost 가 알람 조건이다.
void MqttAdapter::connection_lost(const std::string& cause) {
    ERROR("MQTT connection lost (cause: %s). Waiting for automatic reconnect",
          cause.empty() ? "unknown" : cause.c_str());
}

void MqttAdapter::disconnect() {
    try {
        _client.disconnect()->wait();
        LOG("Disconnected from MQTT broker");
    } catch (const mqtt::exception& e) {
        ERROR("Error disconnecting from broker: %s", e.what());
    }
}

void MqttAdapter::publish(const std::string& topic, const std::string& message, int qos, bool retained) {
    {
        std::lock_guard<std::mutex> lock(_queueMutex);
        _messageQueue.emplace(topic, message, qos, retained);
    }
    _conditionVariable.notify_one(); // 큐에 새로운 항목이 추가되었음을 알림
}

void MqttAdapter::processPublishQueue() {
    while (_threadRunning) {
        std::unique_lock<std::mutex> lock(_queueMutex);
        _conditionVariable.wait(lock, [this] { return !_messageQueue.empty() || !_threadRunning; });

        if (!_threadRunning && _messageQueue.empty()) {
            break; // 종료 조건
        }

        auto [topic, message, qos, retained] = _messageQueue.front();
        _messageQueue.pop();
        lock.unlock();

        try {
            if (!_client.is_connected()) {
                WARN("MQTT client is not connected. Skipping publish.");
                continue;
            }

            auto msg = mqtt::make_message(topic, message);
            msg->set_qos(qos);
            msg->set_retained(retained);
            mqtt::delivery_token_ptr token = _client.publish(msg);
            bool result = token->wait_for(std::chrono::seconds(4));
            if (result) {
                LOG("Message published to topic %s: %s", topic.c_str(), message.c_str());
            } else {
                ERROR("Failed to publish message to topic %s: %s, error: %s", topic.c_str(), message.c_str(), token->get_message()->get_payload_str().c_str());
            }
        } catch (const mqtt::exception& e) {
            ERROR("Error publishing message: %s", e.what());
        }
    }
    LOG("Publish thread exiting");
}

void MqttAdapter::subscribeNoWait(const std::string& topic, int qos) {
    // paho 수신 스레드에서도 호출된다. subscribe 는 명령만 큐잉하고 즉시 반환하므로 안전하지만,
    // token->wait() 은 SUBACK 을 처리할 그 스레드를 막아 영구 hang 이 된다.
    try {
        _client.subscribe(topic, qos, nullptr, g_subscribeListener);
        LOG("SUBSCRIBE queued for topic %s (qos %d)", topic.c_str(), qos);
    } catch (const mqtt::exception& e) {
        ERROR("Failed to queue SUBSCRIBE for topic %s: %s", topic.c_str(), e.what());
    }
}

void MqttAdapter::registerCallback(const std::string& topic, MqttCallback callback) {
    _topicCallbacks[topic] = callback;
}

void MqttAdapter::addDeviceStateCallbackList(const std::string& deviceFriendlyName) {
    _deviceStateCallbacks.insert("zigbee2mqtt/" + deviceFriendlyName);
}
void MqttAdapter::removeDeviceStateCallbackList(const std::string& deviceFriendlyName) {
    _deviceStateCallbacks.erase("zigbee2mqtt/" + deviceFriendlyName);
}

void MqttAdapter::message_arrived(mqtt::const_message_ptr msg) {
    const std::string topic = msg->get_topic();
    const std::string& payload = msg->get_payload_str();
    try {
        if(payload.empty()) return;

        errorCheckAndPrintLog(topic, payload);

        // addRequestTransaction 로 기다리는 응답 처리.
        checkRequestTransaction(topic, payload);

        // ZigbeeController의 callback 호출
        if (_topicCallbacks.count(topic)) {
            _topicCallbacks[topic](topic, payload);
        } else if (_deviceStateCallbacks.find(topic) != _deviceStateCallbacks.end()) {
            _topicCallbacks["onDeviceState"](topic, payload);
        } else {
            if(topic != "zigbee2mqtt/bridge/logging" && topic != "zigbee2mqtt/bridge/info") {
                LOG("No callback registered for topic %s", topic.c_str());
            }
        }
    } catch (const std::exception& e) {
        ERROR("Error in message callback for topic[%s, %s]: %s", topic.c_str(), payload.c_str(), e.what());
    }
}

std::string MqttAdapter::generateTransactionId() {
    return std::to_string(_requestTransactionId++);
}

std::future<std::string> MqttAdapter::addRequestTransaction(const std::string& key) {
    std::lock_guard<std::mutex> lock(_requestTransactionMutex);
    
    PendingTransaction pending;
    pending.expireTime = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    std::future<std::string> future = pending.promise.get_future();
    
    _requestTransactionMap[key] = std::move(pending);
    _timeoutCondition.notify_one();  // 타임아웃 스레드에게 새 항목 추가됨을 알림
    
    return future;
}

void MqttAdapter::processTimeoutQueue() {
    while (_threadRunning) {
        std::unique_lock<std::mutex> lock(_requestTransactionMutex);
        
        if (_requestTransactionMap.empty()) {
            // 새 항목이 추가되거나 종료 신호가 올 때까지 대기
            _timeoutCondition.wait(lock, [this] {
                return !_requestTransactionMap.empty() || !_threadRunning;
            });
        }
        
        if (!_threadRunning) {
            break;
        }
        
        // 가장 빠른 만료 시간 찾기
        auto now = std::chrono::steady_clock::now();
        auto nextExpire = std::chrono::steady_clock::time_point::max();
        
        for (const auto& [key, pending] : _requestTransactionMap) {
            if (pending.expireTime < nextExpire) {
                nextExpire = pending.expireTime;
            }
        }
        
        if (nextExpire > now) {
            // 가장 빠른 만료 시간까지 대기
            _timeoutCondition.wait_until(lock, nextExpire, [this, &nextExpire] {
                // 새 항목이 추가되어 더 빠른 만료 시간이 생겼는지 확인
                for (const auto& [key, pending] : _requestTransactionMap) {
                    if (pending.expireTime < nextExpire) {
                        return true;
                    }
                }
                return !_threadRunning || std::chrono::steady_clock::now() >= nextExpire;
            });
        }
        
        if (!_threadRunning) {
            break;
        }
        
        // 만료된 항목 처리
        now = std::chrono::steady_clock::now();
        std::vector<std::string> expiredKeys;
        
        for (auto& [key, pending] : _requestTransactionMap) {
            if (pending.expireTime <= now) {
                try {
                    pending.promise.set_value(nlohmann::json{{"status", "timeout"}}.dump());
                    expiredKeys.push_back(key);
                } catch (const std::exception& e) {
                    ERROR("Error setting timeout response: %s", e.what());
                    expiredKeys.push_back(key);
                }
            }
        }
        
        for (const auto& key : expiredKeys) {
            _requestTransactionMap.erase(key);
        }
    }
    LOG("Timeout thread exiting");
}

void MqttAdapter::checkRequestTransaction(const std::string& topic, const std::string& message) {
    std::string transactionKey;
    if(topic.find("zigbee2mqtt/bridge/response/") != std::string::npos) {
        nlohmann::json responseJson = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
        if (!responseJson.is_discarded()) {
            transactionKey = responseJson.value("transaction", std::string{});
        }
    }else if (_deviceStateCallbacks.find(topic) != _deviceStateCallbacks.end()) {
        transactionKey = topic;
    }

    if(!transactionKey.empty()) {
        std::lock_guard<std::mutex> lock(_requestTransactionMutex);
        auto it = _requestTransactionMap.find(transactionKey);
        if (it != _requestTransactionMap.end()) {
            try {
                it->second.promise.set_value(message);
            } catch (const std::exception& e) {
                WARN("Error setting transaction response: %s", e.what());
            }
            _requestTransactionMap.erase(it);
        }
    }
}

std::future<std::string> MqttAdapter::publishWithTransactionResponse(const std::string& topic, const nlohmann::json& message, int qos, bool retained) {
    std::string transactionId = generateTransactionId();
    std::future<std::string> future = addRequestTransaction(transactionId);
    nlohmann::json msgWithTransaction = message;
    msgWithTransaction["transaction"] = transactionId;
    publish(topic, msgWithTransaction.dump(), qos, retained);

    return future;
}

std::future<std::string> MqttAdapter::publishWithSetResponse(const std::string& topic, const nlohmann::json& message, int qos, bool retained) {
    std::string key = topic.substr(0, topic.length() - 4); // topic의 뒷부분 "/set" 제거 (= _deviceStateCallbacks 에 등록된 topic과 같아짐)
    std::future<std::string> future = addRequestTransaction(key);
    publish(topic, message.dump(), qos, retained);
    return future;
}

void MqttAdapter::errorCheckAndPrintLog(const std::string& topic, const std::string& message) {
    nlohmann::json messageJson = nlohmann::json::parse(message, /*cb=*/nullptr, /*allow_exceptions=*/false);
    if (messageJson.is_discarded()) return; // 비-JSON payload는 정상 경로이므로 조용히 무시.
    // contains()는 객체 타입에서만 의미 있음. 배열/스칼라면 false 반환되어 체크 건너뜀.
    if (messageJson.is_object() && messageJson.contains("error")) {
        const nlohmann::json& err = messageJson["error"];
        std::string errStr = err.is_string() ? err.get<std::string>() : err.dump();
        ERROR("%s:%s", topic.c_str(), errStr.c_str());
    }
}
