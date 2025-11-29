#include "DeviceManager.h"

DeviceManager::DeviceManager() {
    LOG("DeviceManager initialized.");
    // RestoreBackup -> Controllter 생성의 순서로 해야함. 기존 등록되어 있던 device인지 판단할 데이터가 필요하기 때문.
    RestoreBackup();
    BaseController::SetDeviceIdNameMap(&_deviceIdNameMap);
    BaseController::SetCallback(std::bind(&DeviceManager::DeviceAdded, this, std::placeholders::_1)
                                , std::bind(&DeviceManager::DeviceRemoved, this, std::placeholders::_1));
    _zigbeeController = new ZigbeeController();
    _matterController = new MatterController();
    _zigbeeController->StartWorkerThread();
    _matterController->StartWorkerThread();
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

void DeviceManager::RestoreBackup() {
    // deviceId, deviceName 데이터를 읽어와서 _deviceIdNameMap에 저장
    _deviceIdNameMap = _deviceDAO.ReadAllDevicesIdName();
}

std::map<std::string, std::string> DeviceManager::GetDeviceIdNameMap() {
    return _deviceIdNameMap;
}

void DeviceManager::DeviceAdded(const std::string& deviceId) {
    _deviceIdNameMap[deviceId] = deviceId;
    _deviceDAO.InsertOrUpdateDeviceIdName(deviceId, deviceId);
}

void DeviceManager::DeviceRemoved(const std::string& deviceId) {
    _deviceIdNameMap.erase(deviceId);
    _deviceDAO.DeleteDevice(deviceId);
}

Json::Value DeviceManager::GetDeviceInfoJson(const std::string& deviceIdOrName) {
    Json::Value deviceInfoJson;
    Device* device = GetDevice(deviceIdOrName);
    if(device != nullptr) {
        deviceInfoJson = device->GetDeviceInfoJson();
        deviceInfoJson["deviceName"] = _deviceIdNameMap[device->GetDeviceId()];
        deviceInfoJson["resultCode"] = dbus::ResultCode::SUCCESS;
    }else {
        deviceInfoJson["resultCode"] = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    return deviceInfoJson;
}

Json::Value DeviceManager::GetDeviceStateJson(const std::string& deviceIdOrName) {
    Json::Value deviceStateJson;
    Device* device = GetDevice(deviceIdOrName);
    if(device != nullptr) {
        deviceStateJson = device->GetDeviceStateJson();
        deviceStateJson["deviceName"] = _deviceIdNameMap[device->GetDeviceId()];
        deviceStateJson["resultCode"] = static_cast<int>(dbus::ResultCode::SUCCESS);
    }else {
        deviceStateJson["resultCode"] = static_cast<int>(dbus::ResultCode::DEVICE_NOT_FOUND);
    }
    return deviceStateJson;
}

dbus::ResultCode DeviceManager::StartZigbeePermitJoin(const int32_t& time) {
    dbus::ControllerTask task;
    task.type = dbus::ControllerTaskType::PermitJoin;
    task.data = dbus::PermitJoinInput{time};
    _zigbeeController->AddTask(task);
    return dbus::ResultCode::RECEIVED;
}

dbus::ResultCode DeviceManager::StopZigbeePermitJoin() {
    dbus::ControllerTask task;
    task.type = dbus::ControllerTaskType::PermitJoinStop;
    _zigbeeController->AddTask(task);
    return dbus::ResultCode::RECEIVED;
}

dbus::ResultCode DeviceManager::StartMatterPairing(const std::string& setupPayload) {
    dbus::ControllerTask task;
    task.type = dbus::ControllerTaskType::PairDevice;
    task.data = dbus::PairDeviceInput{setupPayload};
    _matterController->AddTask(task);
    return dbus::ResultCode::RECEIVED;
}

dbus::ResultCode DeviceManager::StopMatterPairing() {
    dbus::ControllerTask task;
    task.type = dbus::ControllerTaskType::PairDeviceStop;
    _matterController->AddTask(task);
    return dbus::ResultCode::RECEIVED;
}

dbus::ResultCode DeviceManager::RemoveDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* targetDevice = GetDevice(deviceIdOrName);
    if(targetDevice != nullptr) {
        std::string deviceId = targetDevice->GetDeviceId();
        dbus::ControllerTask task;
        task.type = dbus::ControllerTaskType::RemoveDevice;
        task.data = dbus::RemoveDeviceInput{deviceId, forceRemove, block};
        if(targetDevice->GetProtocolType() == "Zigbee") {
            _zigbeeController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        }else if(targetDevice->GetProtocolType() == "Matter"){
            _matterController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        }else{
            result = dbus::ResultCode::DEVICE_NOT_FOUND;
        }
    }else{
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::GetResultCodeString(result).c_str());
    return result;
}

Device* DeviceManager::GetDevice(const std::string& deviceIdOrName) {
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
        device = _zigbeeController->GetDevice(deviceId);
        if(device != nullptr) return device;
        // TODO : Matter Device 추가.
        // device = _matterController->GetDevice(deviceId);
        // if(device != nullptr) return device;
    }
    return nullptr;
}

dbus::ResultCode DeviceManager::RequestSetDevice(const std::string& deviceIdOrName, const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* device = GetDevice(deviceIdOrName);
    if(device != nullptr) {
        dbus::ControllerTask task;
        task.type = dbus::ControllerTaskType::SetDevice;
        task.data = dbus::SetDeviceInput{device->GetDeviceId(), requestJson};
        if(device->GetProtocolType() == "Zigbee") {
            _zigbeeController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        }else if(device->GetProtocolType() == "Matter"){
            _matterController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        }else{
            result = dbus::ResultCode::DEVICE_NOT_FOUND;
        }
    }else {
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::GetResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::SetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    dbus::ResultCode result = dbus::ResultCode::DEVICE_NOT_FOUND;
    if(_deviceIdNameMap.find(deviceId) != _deviceIdNameMap.end()) {
        if(_deviceIdNameMap[deviceId] != deviceName) {
            _deviceIdNameMap[deviceId] = deviceName;
            _dbusSender.EmitDeviceRenamed(deviceId, deviceName);
            _deviceDAO.InsertOrUpdateDeviceIdName(deviceId, deviceName);
            result = dbus::ResultCode::SUCCESS;
        }else{
            result = dbus::ResultCode::SUCCESS;
        }
    }else{
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::GetResultCodeString(result).c_str());
    return result;
}
