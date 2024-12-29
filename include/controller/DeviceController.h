#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H
#include "controller/types.h"
#include "controller/device/Device.h"
#include <map>
#include "adapter/ZigbeeAdapter.h"
class DeviceController {
public:
    DeviceController();
    ~DeviceController();

    void setAdapter(ZigbeeAdapter* adapter);
    Device* addDevice(const controller::DeviceType& type, const uint64_t& ieeeAddr, const uint16_t& networkAddress, const bool& interviewCompleted);
    bool removeDevice(const uint32_t& deviceId);
    bool removeDevice(const uint64_t& ieeeAddr);
    Device* getCoordinator();
    Device* getDeviceByIEEEAddr(const uint64_t& ieeeAddr);
    Device* getDeviceByNwkAddr(const uint16_t& networkAddress);
    Device* getDeviceByID(const uint32_t& deviceId);
    bool isDeviceExist(const uint64_t& ieeeAddr);
    void updateDeviceNetworkAddress(const uint64_t& ieeeAddr, const uint16_t& networkAddress);
private:
    std::map<uint64_t, std::unique_ptr<Device>> devices;
    ZigbeeAdapter* adapter;
};
#endif // DEVICE_CONTROLLER_H
