#include "adapter/MqttAdapter.h"

MqttAdapter::MqttAdapter(const std::string& brokerAddress, const std::string& clientId)
    : _brokerAddress(brokerAddress),
      _clientId(clientId),
      _client(brokerAddress, clientId),
      _connectOptions() {
    _connectOptions.set_clean_session(true);
    _connectOptions.set_automatic_reconnect(true);

    _client.set_callback(*this); // 클래스 자신을 콜백으로 설정
    _publishThread = std::thread(&MqttAdapter::processPublishQueue, this);
    LOG("MqttAdapter instance created");
}

MqttAdapter::~MqttAdapter() {
    _threadRunning = false;
    {
        std::lock_guard<std::mutex> lock(_queueMutex);
    }
    _conditionVariable.notify_one(); // 대기 중인 스레드를 깨움
    if (_publishThread.joinable()) {
        _publishThread.join();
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
            // 초기 구독. 모든 zigbee2mqtt 토픽 구독
            subscribe("zigbee2mqtt/#");
            return;
        } catch (const mqtt::exception& e) {
            ERROR("Error connecting to broker: %s", e.what());
            retries--;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
    ERROR("Failed to connect after retries");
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
                ERROR("Failed to publish message to topic %s: %s, error: %s", topic.c_str(), message.c_str(), token->get_error_message().c_str());
            }
        } catch (const mqtt::exception& e) {
            ERROR("Error publishing message: %s", e.what());
        }
    }
    LOG("Publish thread exiting");
}

void MqttAdapter::subscribe(const std::string& topic, int qos) {
    try {
        _client.subscribe(topic, qos)->wait();
        LOG("Subscribed to topic %s", topic.c_str());
    } catch (const mqtt::exception& e) {
        ERROR("Error subscribing to topic: %s", e.what());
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

        // publishWithResponse 로 기다리는 응답 처리.
        if(topic.find("zigbee2mqtt/bridge/response/") != std::string::npos) {
            json responseJson = json::parse(payload);
            if(responseJson.contains("transaction")) {
                std::string transactionId = responseJson["transaction"].get<std::string>();
                std::lock_guard<std::mutex> lock(_requestTransactionMutex);
                auto it = _requestTransactionMap.find(transactionId);
                if (it != _requestTransactionMap.end()) {
                    it->second.set_value(payload);
                    _requestTransactionMap.erase(it);
                }
            }
        }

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

std::future<std::string> MqttAdapter::publishWithResponse(const std::string& topic, json message, int qos, bool retained) {
    std::string transactionId = generateTransactionId();
    std::promise<std::string> promise;
    std::future<std::string> future = promise.get_future();
    _requestTransactionMap[transactionId] = std::move(promise);
    message["transaction"] = transactionId;
    publish(topic, message.dump(), qos, retained);

    // 5초 타임 아웃.
    std::thread([this, transactionId]() {
        std::this_thread::sleep_for(std::chrono::seconds(5));
        std::lock_guard<std::mutex> lock(_requestTransactionMutex);
        auto it = _requestTransactionMap.find(transactionId);
        if (it != _requestTransactionMap.end()) {
            std::string timeoutResponse = "{\"status\":\"timeout\",\"transaction\":\"" + transactionId + "\"}";
            it->second.set_value(timeoutResponse);
            _requestTransactionMap.erase(it);
        }
    }).detach();

    return future;
}

void MqttAdapter::errorCheckAndPrintLog(const std::string& topic, const std::string& message) {
    try{
        json messageJson = json::parse(message);
        if(messageJson.contains("error")) {
            ERROR("%s:%s", topic.c_str(), messageJson["error"].get<std::string>().c_str());
        }
    } catch (const std::exception& e) {
        ERROR("Error parsing message[%s, %s]: %s", topic.c_str(), message.c_str(), e.what());
    }
}
