// DeviceController : 디바이스 Class 관리, Device 정보의 백업 데이터 관리.

#include "controller/DeviceController.h"

DeviceController::DeviceController() {
}

DeviceController::~DeviceController() {
}

void DeviceController::init() {
    LOG("DeviceController initialized.");
    _zigbeeController = new ZigbeeController();
}

std::vector<std::string> DeviceController::getDeviceIdList() {
    return _zigbeeController->getDeviceIdList();
}

void DeviceController::startZigbeePermitJoin(const int32_t& time) {
    _zigbeeController->startPermitJoin(time);
}

void DeviceController::stopZigbeePermitJoin() {
    _zigbeeController->stopPermitJoin();
}

void DeviceController::removeDevice(const std::string& deviceId) {
    
}