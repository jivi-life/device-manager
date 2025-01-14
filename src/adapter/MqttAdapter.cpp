#include "adapter/MqttAdapter.h"

MqttAdapter::MqttAdapter(const std::string& brokerAddress, const std::string& clientId)
    : brokerAddress_(brokerAddress),
      clientId_(clientId),
      client_(brokerAddress, clientId),
      connectOptions_() {
    connectOptions_.set_clean_session(true);
    client_.set_callback(*this); // 클래스 자신을 콜백으로 설정
}

MqttAdapter::~MqttAdapter() {
    disconnect();
}

void MqttAdapter::connect() {
    try {
        client_.connect(connectOptions_)->wait();
        LOG("Connected to MQTT broker: %s", brokerAddress_.c_str());
    } catch (const mqtt::exception& e) {
        ERROR("Error connecting to broker: %s", e.what());
    }
}

void MqttAdapter::disconnect() {
    try {
        client_.disconnect()->wait();
        LOG("Disconnected from MQTT broker");
    } catch (const mqtt::exception& e) {
        ERROR("Error disconnecting from broker: %s", e.what());
    }
}

void MqttAdapter::publish(const std::string& topic, const std::string& message, int qos, bool retained) {
    try {
        auto msg = mqtt::make_message(topic, message);
        msg->set_qos(qos);
        msg->set_retained(retained);
        client_.publish(msg)->wait();
        LOG("Message published to topic %s: %s", topic.c_str(), message.c_str());
    } catch (const mqtt::exception& e) {
        ERROR("Error publishing message: %s", e.what());
    }
}

void MqttAdapter::subscribe(const std::string& topic, int qos) {
    try {
        client_.subscribe(topic, qos)->wait();
        LOG("Subscribed to topic %s", topic.c_str());
    } catch (const mqtt::exception& e) {
        ERROR("Error subscribing to topic: %s", e.what());
    }
}

void MqttAdapter::setMessageCallback(MessageCallback callback) {
    messageCallback_ = callback;
    LOG("Message callback set");
}

void MqttAdapter::message_arrived(mqtt::const_message_ptr msg) {
    TEST("Message received on topic %s: %s", msg->get_topic().c_str(), msg->to_string().c_str());
    if (messageCallback_) {
        LOG("Message received on topic %s: %s", msg->get_topic().c_str(), msg->to_string().c_str());
        messageCallback_(msg->get_topic(), msg->to_string());
    }
}
