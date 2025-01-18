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
    std::vector<std::string> deviceIdList;
    std::vector<std::string> zigbeeDeviceIdList = getZigbeeDeviceIdList();
    std::vector<std::string> matterDeviceIdList = getMatterDeviceIdList();
    deviceIdList.insert(deviceIdList.end(), zigbeeDeviceIdList.begin(), zigbeeDeviceIdList.end());
    deviceIdList.insert(deviceIdList.end(), matterDeviceIdList.begin(), matterDeviceIdList.end());
    return deviceIdList;
}

std::vector<std::string> DeviceController::getZigbeeDeviceIdList() {
    return _zigbeeController->getDeviceIdList();
}

std::vector<std::string> DeviceController::getMatterDeviceIdList() {
    // TODO : Matter DeviceIdList 추가.
    return std::vector<std::string>();
}

void DeviceController::startZigbeePermitJoin(const int32_t& time) {
    _zigbeeController->startPermitJoin(time);
}

void DeviceController::stopZigbeePermitJoin() {
    _zigbeeController->stopPermitJoin();
}

void DeviceController::removeDevice(const std::string& deviceId) {
    
}

Device* DeviceController::getDevice(const std::string& deviceId) {
    Device* device = nullptr;
    device = _zigbeeController->getDevice(deviceId);
    if(device != nullptr) return device;
    // TODO : Matter Device 추가.
    // device = _matterController->getDevice(deviceId);
    // if(device != nullptr) return device;
    return nullptr;
}

int32_t DeviceController::setDevice(const std::string& deviceId, const std::string& requestJson) {
    device::RequestSetResult result = device::RequestSetResult::SUCCESS;
    Device* device = getDevice(deviceId);
    if(device != nullptr) {
        result = device->requestSet(requestJson);
    }else {
        WARN("Device not found: %s", deviceId.c_str());
        result = device::RequestSetResult::DEVICE_NOT_FOUND;
    }
    return result;
}
