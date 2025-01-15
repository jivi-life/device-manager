#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H

#include "controller/types.h"
#include "device/ZigbeeDevice.h"

class DeviceController {
public:
    DeviceController();
    ~DeviceController();

    // 복사 및 할당 방지
    DeviceController(const DeviceController&) = delete;
    DeviceController& operator=(const DeviceController&) = delete;

private:
};
#endif // DEVICE_CONTROLLER_H
