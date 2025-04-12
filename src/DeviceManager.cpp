#include "DeviceManager.h"

DeviceManager::DeviceManager() {
}

DeviceManager::~DeviceManager() {
    if (_zigbeeController) {
        delete _zigbeeController;
        _zigbeeController = nullptr;
    }
    if (_matterController) {
        delete _matterController;
        _matterController = nullptr;
    }
}

void DeviceManager::init() {
    LOG("DeviceManager initialized.");
    // restoreBackup -> Controllter 생성의 순서로 해야함. 기존 등록되어 있던 device인지 판단할 데이터가 필요하기 때문.
    restoreBackup();
    _zigbeeController = new ZigbeeController(_deviceIdNameMap, [this](const std::string& deviceId) { this->deviceAdded(deviceId); }
                                                             , [this](const std::string& deviceId) { this->deviceRemoved(deviceId); });
    _matterController = new MatterController(_deviceIdNameMap, [this](const std::string& deviceId) { this->deviceAdded(deviceId); }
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

json DeviceManager::getDeviceInfoJson(const std::string& deviceIdOrName) {
    json deviceInfoJson;
    Device* device = getDevice(deviceIdOrName);
    if(device != nullptr) {
        deviceInfoJson = device->getDeviceInfoJson();
        deviceInfoJson["deviceName"] = _deviceIdNameMap[device->getDeviceId()];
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

dbus::ResultCode DeviceManager::startMatterPairing(const std::string& setupPayload) {
    dbus::ResultCode result = _matterController->startPairing(setupPayload);
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::stopMatterPairing() {
    dbus::ResultCode result = _matterController->stopPairing();
    TEST("result: %s", dbus::getResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::removeDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* targetDevice = getDevice(deviceIdOrName);
    if(targetDevice != nullptr) {
        std::string deviceId = targetDevice->getDeviceId();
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

Device* DeviceManager::getDevice(const std::string& deviceIdOrName) {
    // deviceIdOrName이 deviceId인지 deviceName인지 판단하여 deviceId를 반환
    // deviceId 의 일치 판단이 우선순위가 높음.
    std::string deviceId;
    int nameFound = 0;
    for(const auto& [devId, devName] : _deviceIdNameMap) {
        if(devId == deviceIdOrName){
            deviceId = devId;
            break;
        }else if(devName == deviceIdOrName){
            deviceId = devId;
            nameFound++;
        }
    }

    if(deviceId.empty() && nameFound > 1){
        // TODO [검토] : 여러개의 deviceName이 일치하는 경우 처리할지 설계 검토 필요. 중복 deviceName을 가능하게 할지?
    }

    if(!deviceId.empty()){
        Device* device = nullptr;
        device = _zigbeeController->getDevice(deviceId);
        if(device != nullptr) return device;
        // TODO : Matter Device 추가.
        // device = _matterController->getDevice(deviceId);
        // if(device != nullptr) return device;
    }
    return nullptr;
}

dbus::ResultCode DeviceManager::requestSetDevice(const std::string& deviceIdOrName, const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* device = getDevice(deviceIdOrName);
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