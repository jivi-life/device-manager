#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H
#include "controller/types.h"
#include "controller/device/Device.h"
#include <map>
#include "adapter/ZigbeeAdapter.h"
#include "controller/database/Database.h"
#include "util/sql_mapper.h"
class DeviceController {
public:
    DeviceController();
    ~DeviceController();

    void setAdapter(ZigbeeAdapter* adapter);
    Device* addDevice(const controller::DeviceType& type, const uint64_t& ieeeAddr, const uint16_t& networkAddress, const bool& interviewCompleted = false);
    void updateDeviceNetworkAddress(const uint64_t& ieeeAddr, const uint16_t& networkAddress);
    bool removeDevice(const uint16_t& networkAddress);
    bool removeDevice(const uint64_t& ieeeAddr);
    Device* getCoordinator();
    Device* getDevice(const uint16_t& networkAddress);
    Device* getDevice(const uint64_t& ieeeAddr);
    bool hasDevice(const uint16_t& networkAddress);
    bool hasDevice(const uint64_t& ieeeAddr);

    // FOR TEST : 디바이스 백업 및 로드 디버깅을 위해 public에 둠. private 으로 옮겨야함
    void backupDeviceAndEndpoints();
    void loadDeviceAndEndpoints();
private:
    std::map<uint64_t, std::unique_ptr<Device>> devices;
    ZigbeeAdapter* adapter;
    bool removeDeviceInternal(uint16_t networkAddress, uint64_t ieeeAddr);
};
#endif // DEVICE_CONTROLLER_H
