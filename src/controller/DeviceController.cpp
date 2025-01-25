#include "controller/DeviceController.h"

DeviceController::DeviceController() {
}

DeviceController::~DeviceController() {
}

void DeviceController::init() {
    LOG("DeviceController initialized.");
    _zigbeeController = new ZigbeeController();
    
}

// 각 Controller의 _devicesMap 데이터를 참조하여 DeviceId와 DeviceName을 반환.
std::map<std::string, std::string> DeviceController::getDeviceIdNameList() {
    std::map<std::string, std::string> deviceIdNameMap;

    // Zigbee Device
    const std::map<std::string, std::unique_ptr<ZigbeeDevice>>& zigbeeDevicesMap = _zigbeeController->getDevicesMap();
    for(const std::pair<const std::string, std::unique_ptr<ZigbeeDevice>>& device : zigbeeDevicesMap) {
        if(device.second->getType() != zigbee::device::Type::COORDINATOR && device.second->getType() != zigbee::device::Type::GROUP) { // 코디네이터, 그룹 제외
            deviceIdNameMap[device.first] = device.second->getDeviceName();
        }
    }

    // Matter Device
    // TODO [matter]

    return deviceIdNameMap;
}

json DeviceController::getDeviceInfoJson(const std::string& deviceId) {
    json deviceInfoJson;
    Device* device = getDevice(deviceId);
    if(device != nullptr) {
        deviceInfoJson = device->getDeviceInfoJson();
        deviceInfoJson["resultCode"] = dbus::ResultCode::SUCCESS;
    }else {
        deviceInfoJson["resultCode"] = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    return deviceInfoJson;
}

dbus::ResultCode DeviceController::startZigbeePermitJoin(const int32_t& time) {
    dbus::ResultCode result = _zigbeeController->startPermitJoin(time);
    TEST("result: %d", result);
    return result;
}

dbus::ResultCode DeviceController::stopZigbeePermitJoin() {
    dbus::ResultCode result = _zigbeeController->stopPermitJoin();
    TEST("result: %d", result);
    return result;
}

dbus::ResultCode DeviceController::startMatterPermitJoin(const int32_t& time) {
    // TODO [matter] : start permit join
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    TEST("result: %d", result);
    return result;
}

dbus::ResultCode DeviceController::stopMatterPermitJoin() {
    // TODO [matter] : stop permit join
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    TEST("result: %d", result);
    return result;
}

dbus::ResultCode DeviceController::removeDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* targetDevice = getDevice(deviceId);
    if(targetDevice != nullptr) {
        if(targetDevice->getProtocolType() == "Zigbee") {
            result = _zigbeeController->removeDevice(deviceId, forceRemove, block);
        }else{
            // TODO [matter] : remove device
            result = dbus::ResultCode::UNKNOWN_ERROR;
        }
    }else{
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %d", result);
    return result;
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

dbus::ResultCode DeviceController::setDevice(const std::string& deviceId, const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* device = getDevice(deviceId);
    if(device != nullptr) {
        result = device->requestSet(requestJson);
    }else {
        WARN("Device not found: %s", deviceId.c_str());
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %d", result);
    return result;
}

dbus::ResultCode DeviceController::setDeviceName(const std::string& deviceId, const std::string& deviceName) {
    dbus::ResultCode result = dbus::ResultCode::DEVICE_NOT_FOUND;
    Device* device = getDevice(deviceId);
    if(device != nullptr) {
        if(device->setDeviceName(deviceName)) {
            result = dbus::ResultCode::SUCCESS;
        }else{
            result = dbus::ResultCode::UNKNOWN_ERROR;
        }
    }
    TEST("result: %d", result);
    return result;
}