#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H
#include <map>
#include "controller/types.h"
#include "adapter/MqttAdapter.h"
class DeviceController {
public:
    DeviceController(MqttAdapter* mqttAdapter);
    ~DeviceController();

    Device* addDevice(const controller::DeviceType& type, const uint64_t& ieeeAddr, const uint16_t& networkAddress, const bool& interviewCompleted = false);
    void updateDeviceNetworkAddress(const uint64_t& ieeeAddr, const uint16_t& networkAddress);
    bool removeDevice(const uint16_t& networkAddress);
    bool removeDevice(const uint64_t& ieeeAddr);
    Device* getCoordinator();
    Device* getDevice(const uint16_t& networkAddress);
    Device* getDevice(const uint64_t& ieeeAddr);
    bool hasDevice(const uint16_t& networkAddress);
    bool hasDevice(const uint64_t& ieeeAddr);

private:
    MqttAdapter* mqttAdapter;
    std::map<uint64_t, std::unique_ptr<Device>> devices;
};
#endif // DEVICE_CONTROLLER_H
