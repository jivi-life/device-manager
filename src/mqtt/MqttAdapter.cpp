#include "mqtt/MqttAdapter.h"

MqttAdapter::MqttAdapter(const std::string& brokerAddress, const std::string& clientId)
    : _brokerAddress(brokerAddress),
      _clientId(clientId),
      _client(brokerAddress, clientId),
      _connectOptions() {
    _connectOptions.set_clean_session(true);
    _connectOptions.set_automatic_reconnect(true);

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
                Json::Value tempResponse;
                tempResponse["status"] = "shutdown";
                Json::StreamWriterBuilder writer;
                writer["indentation"] = "";
                writer["emitUTF8"] = true;
                pending.promise.set_value(Json::writeString(writer, tempResponse));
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
            // 초기 구독. 모든 zigbee2mqtt 토픽 구독
            subscribe("zigbee2mqtt/#");
            return;
        } catch (const mqtt::exception& e) {
            ERROR("Error connecting to broker: %s", e.what());
            retries--;
            std::this_thread::sleep_for(std::chrono::seconds(1));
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
                ERROR("Failed to publish message to topic %s: %s, error: %s", topic.c_str(), message.c_str(), token->get_message()->get_payload_str().c_str());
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
                    Json::Value tempResponse;
                    tempResponse["status"] = "timeout";
                    Json::StreamWriterBuilder writer;
                    writer["indentation"] = "";
                    writer["emitUTF8"] = true;
                    pending.promise.set_value(Json::writeString(writer, tempResponse));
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
        Json::Value responseJson;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream stream(message);
        if (Json::parseFromStream(builder, stream, &responseJson, &errors)) {
            if(responseJson.isMember("transaction")) {
                transactionKey = responseJson["transaction"].asString();
            }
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

std::future<std::string> MqttAdapter::publishWithTransactionResponse(const std::string& topic, const Json::Value& message, int qos, bool retained) {
    std::string transactionId = generateTransactionId();
    std::future<std::string> future = addRequestTransaction(transactionId);
    Json::Value msgWithTransaction = message;
    msgWithTransaction["transaction"] = transactionId;
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    publish(topic, Json::writeString(writer, msgWithTransaction), qos, retained);

    return future;
}

std::future<std::string> MqttAdapter::publishWithSetResponse(const std::string& topic, const Json::Value& message, int qos, bool retained) {
    std::string key = topic.substr(0, topic.length() - 4); // topic의 뒷부분 "/set" 제거 (= _deviceStateCallbacks 에 등록된 topic과 같아짐)
    std::future<std::string> future = addRequestTransaction(key);
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    publish(topic, Json::writeString(writer, message), qos, retained);
    return future;
}

void MqttAdapter::errorCheckAndPrintLog(const std::string& topic, const std::string& message) {
    try{
        Json::Value messageJson;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream stream(message);
        if (Json::parseFromStream(builder, stream, &messageJson, &errors)) {
            // isMember()는 객체 타입에서만 호출 가능. 배열이면 체크 건너뜀.
            if(messageJson.isObject() && messageJson.isMember("error")) {
                ERROR("%s:%s", topic.c_str(), messageJson["error"].asString().c_str());
            }
        }
    } catch (const std::exception& e) {
        ERROR("Error parsing message[%s, %s]: %s", topic.c_str(), message.c_str(), e.what());
    }
}
