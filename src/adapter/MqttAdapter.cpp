#include "adapter/MqttAdapter.h"

MqttAdapter::MqttAdapter(const std::string& brokerAddress, const std::string& clientId)
    : brokerAddress(brokerAddress),
      clientId(clientId),
      client(brokerAddress, clientId),
      connectOptions() {
    connectOptions.set_clean_session(true);
    connectOptions.set_automatic_reconnect(true);

    client.set_callback(*this); // 클래스 자신을 콜백으로 설정
    LOG("MqttAdapter instance created");
}

MqttAdapter::~MqttAdapter() {
    disconnect();
    LOG("MqttAdapter instance destroyed");
}

void MqttAdapter::connect() {
    int retries = 3;
    while (retries > 0) {
        try {
            client.connect(connectOptions)->wait();
            LOG("Connected to MQTT broker: %s", brokerAddress.c_str());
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
        client.disconnect()->wait();
        LOG("Disconnected from MQTT broker");
    } catch (const mqtt::exception& e) {
        ERROR("Error disconnecting from broker: %s", e.what());
    }
}

void MqttAdapter::publish(const std::string& topic, const std::string& message, int qos, bool retained) {
    std::lock_guard<std::mutex> lock(queueMutex);
    if (!client.is_connected()) {
        messageQueue.emplace(topic, message);
        WARN("MQTT client is not connected. Message queued.");
        return;
    }

    try {
        auto msg = mqtt::make_message(topic, message);
        msg->set_qos(qos);
        msg->set_retained(retained);
        client.publish(msg)->wait();
        LOG("Message published to topic %s: %s", topic.c_str(), message.c_str());
    } catch (const mqtt::exception& e) {
        ERROR("Error publishing message: %s", e.what());
    }
}

void MqttAdapter::subscribe(const std::string& topic, int qos) {
    try {
        client.subscribe(topic, qos)->wait();
        LOG("Subscribed to topic %s", topic.c_str());
    } catch (const mqtt::exception& e) {
        ERROR("Error subscribing to topic: %s", e.what());
    }
}

void MqttAdapter::registerCallback(const std::string& topic, MqttCallback callback) {
    topicCallbacks[topic] = callback;
}

void MqttAdapter::addCallbackDeviceList(const std::string& deviceFriendlyName) {
    deviceList.insert("zigbee2mqtt/" + deviceFriendlyName);
}
void MqttAdapter::removeCallbackDeviceList(const std::string& deviceFriendlyName) {
    deviceList.erase("zigbee2mqtt/" + deviceFriendlyName);
}

void MqttAdapter::message_arrived(mqtt::const_message_ptr msg) {
    std::string topic = msg->get_topic();
    const std::string& payload = msg->get_payload_str();

    try {
        if (topicCallbacks.count(topic)) {
            topicCallbacks[topic](topic, payload);
        } else if (deviceList.find(topic) != deviceList.end()) {
            topicCallbacks["onDeviceState"](topic, payload);
        } else {
            LOG("No callback registered for topic %s", topic.c_str());
        }
    } catch (const std::exception& e) {
        ERROR("Error in message callback for topic %s: %s", topic.c_str(), e.what());
    }
}
