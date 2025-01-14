#ifndef MQTTADAPTER_H
#define MQTTADAPTER_H

#include <mqtt/async_client.h>
#include <string>
#include <functional>
#include "util/log.h"

class MqttAdapter : public virtual mqtt::callback {
public:
    using MessageCallback = std::function<void(const std::string& topic, const std::string& message)>;

    MqttAdapter(const std::string& brokerAddress, const std::string& clientId);
    ~MqttAdapter();

    void connect();
    void disconnect();
    void publish(const std::string& topic, const std::string& message, int qos = 1, bool retained = false);
    void subscribe(const std::string& topic, int qos = 1);
    void setMessageCallback(MessageCallback callback);

private:
    std::string brokerAddress_;
    std::string clientId_;
    mqtt::async_client client_;
    mqtt::connect_options connectOptions_;
    MessageCallback messageCallback_;

    // mqtt::callback override
    void message_arrived(mqtt::const_message_ptr msg) override;
};

#endif // MQTTADAPTER_H
