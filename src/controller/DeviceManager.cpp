#include "controller/DeviceManager.h"

DeviceManager::DeviceManager() {
}

DeviceManager::~DeviceManager() {
    if (_zigbeeController) {
        delete _zigbeeController;
        _zigbeeController = nullptr;
    }
}

void DeviceManager::init() {
    LOG("DeviceManager initialized.");
    // restoreBackup -> Controllter 생성의 순서로 해야함. 기존 등록되어 있던 device인지 판단할 데이터가 필요하기 때문.
    restoreBackup();
    _zigbeeController = new ZigbeeController(_deviceIdNameMap, [this](const std::string& deviceId) { this->deviceAdded(deviceId); }
                                                             , [this](const std::string& deviceId) { this->deviceRemoved(deviceId); });
}

void DeviceManager::restoreBackup() {
    // deviceId, deviceName 데이터를 읽어와서 _deviceIdNameMap에 저장
    _deviceIdNameMap = _deviceDAO.readAllDevicesIdName();
}

std::map<std::string, std::string> DeviceManager::getDeviceIdNameMap() {
    return _deviceIdNameMap;
}

void DeviceManager::deviceAdded(const std::string& deviceId) {
    _deviceIdNameMap[deviceId] = deviceId;
    _deviceDAO.insertOrUpdateDeviceIdName(deviceId, deviceId);
}

void DeviceManager::deviceRemoved(const std::string& deviceId) {
    _deviceIdNameMap.erase(deviceId);
    _deviceDAO.deleteDevice(deviceId);
}

json DeviceManager::getDeviceInfoJson(const std::string& deviceId) {
    json deviceInfoJson;
    Device* device = getDevice(deviceId);
    if(device != nullptr) {
        deviceInfoJson = device->getDeviceInfoJson();
        deviceInfoJson["deviceName"] = _deviceIdNameMap[deviceId];
        deviceInfoJson["resultCode"] = dbus::ResultCode::SUCCESS;
    }else {
        deviceInfoJson["resultCode"] = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    return deviceInfoJson;
}

dbus::ResultCode DeviceManager::startZigbeePermitJoin(const int32_t& time) {
    dbus::ResultCode result = _zigbeeController->startPermitJoin(time);
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::stopZigbeePermitJoin() {
    dbus::ResultCode result = _zigbeeController->stopPermitJoin();
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::startMatterPermitJoin(const int32_t& time) {
    // TODO [matter] : start permit join
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::stopMatterPermitJoin() {
    // TODO [matter] : stop permit join
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::removeDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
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
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

Device* DeviceManager::getDevice(const std::string& deviceId) {
    Device* device = nullptr;
    device = _zigbeeController->getDevice(deviceId);
    if(device != nullptr) return device;
    // TODO : Matter Device 추가.
    // device = _matterController->getDevice(deviceId);
    // if(device != nullptr) return device;
    return nullptr;
}

dbus::ResultCode DeviceManager::requestSetDevice(const std::string& deviceId, const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* device = getDevice(deviceId);
    if(device != nullptr) {
        result = device->requestSet(requestJson);
    }else {
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::setDeviceName(const std::string& deviceId, const std::string& deviceName) {
    dbus::ResultCode result = dbus::ResultCode::DEVICE_NOT_FOUND;
    if(_deviceIdNameMap.find(deviceId) != _deviceIdNameMap.end()) {
        if(_deviceIdNameMap[deviceId] != deviceName) {
            _deviceIdNameMap[deviceId] = deviceName;
            _dbusSender.EmitDeviceRenamed(deviceId, deviceName);
            _deviceDAO.insertOrUpdateDeviceIdName(deviceId, deviceName);
            result = dbus::ResultCode::SUCCESS;
        }else{
            result = dbus::ResultCode::SUCCESS;
        }
    }else{
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}