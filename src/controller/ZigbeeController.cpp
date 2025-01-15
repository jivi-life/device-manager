#include "controller/ZigbeeController.h"

ZigbeeController::ZigbeeController(MqttAdapter& adapter) : mqttAdapter(adapter) {
    // Constructor implementation
    LOG("Creating Zigbee Controller");
    restoreData();
    registerMqttCallback();
}

ZigbeeController::~ZigbeeController() {
    LOG("Destroying Zigbee Controller");
}

void ZigbeeController::restoreData() {
    LOG("Restoring Zigbee Controller Data");
    // TODO [backup]
    // FOT TEST : 테스트용 디바이스 하드코딩.
    std::unique_ptr<ZigbeeDevice> tempDevice = std::make_unique<ZigbeeDevice>(zigbee::device::Type::ROUTER, 0x70b3d52b600bd4fa, 13549, true);
    devices["0x70b3d52b600bd4fa"] = std::move(tempDevice);

    for (const auto& device : devices) {
        mqttAdapter.addDevice(device.first);
    }
}

void ZigbeeController::registerMqttCallback() {
    LOG("Registering Zigbee Controller Mqtt Callback");
    mqttAdapter.registerTopicCallback("zigbee2mqtt/bridge/devices", [this](const std::string& topic, const std::string& message) {
        this->onDevices(topic, message);
    });
    mqttAdapter.registerTopicCallback("zigbee2mqtt/bridge/response/device/remove", [this](const std::string& topic, const std::string& message) {
        this->onDeviceRemove(topic, message);
    });
    mqttAdapter.registerTopicCallback("zigbee2mqtt/bridge/response/permit_join", [this](const std::string& topic, const std::string& message) {
        this->onPermitJoin(topic, message);
    });
    mqttAdapter.registerTopicCallback("onDeviceState", [this](const std::string& topic, const std::string& message) {
        this->onDeviceState(topic, message);
    });

    mqttAdapter.connect();
}

void ZigbeeController::StartPermitJoin() {
    LOG("Start Permit Join");
    mqttAdapter.publish("zigbee2mqtt/bridge/request/permit_join", "{\"value\":true}");
}

// FOR TEST
void ZigbeeController::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    
}
// FOR TEST
void ZigbeeController::TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) {
    
}

void ZigbeeController::onDevices(const std::string& topic, const std::string& message) {
    LOG("Devices: %s", message.c_str());
}

void ZigbeeController::onDeviceRemove(const std::string& topic, const std::string& message) {
    LOG("Device Remove: %s", message.c_str());
}

void ZigbeeController::onPermitJoin(const std::string& topic, const std::string& message) {
    LOG("Permit Join: %s", message.c_str());
}

void ZigbeeController::onDeviceState(const std::string& topic, const std::string& message) {
    LOG("Device State: %s", message.c_str());
}