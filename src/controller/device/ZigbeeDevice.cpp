#include "controller/device/ZigbeeDevice.h"

ZigbeeDevice::ZigbeeDevice(zigbee::device::Type type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted)
    : type(type), ieeeAddr(ieeeAddr), networkAddress(networkAddress), interviewCompleted(interviewCompleted) {

}

ZigbeeDevice::~ZigbeeDevice() {

}

