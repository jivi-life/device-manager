#include "DeviceManager.h"

#define DEVICE_MANAGER_DBUS_PATH "/com/jivi/DeviceManager"
#define DEVICE_DBUS_PATH_PREFIX "/com/jivi/DeviceManager/Device/"

DeviceManager::DeviceManager(GDBusConnection* connection)
    : _connection(connection), _dbusSkeleton(nullptr), _zigbeeController(nullptr), _matterController(nullptr) {
    LOG("DeviceManager initialized.");
    
    // DBus 초기화
    if (!InitializeDBus()) {
        ERROR("Failed to initialize DBus for DeviceManager");
    }
    
    // RestoreBackup -> Controller 생성의 순서로 해야함. 기존 등록되어 있던 device인지 판단할 데이터가 필요하기 때문.
    RestoreBackup();
    BaseController::SetDeviceIdNameMap(&_deviceIdNameMap);
    BaseController::SetCallback(std::bind(&DeviceManager::DeviceAdded, this, std::placeholders::_1),
                                std::bind(&DeviceManager::DeviceRemoved, this, std::placeholders::_1));
    _zigbeeController = new ZigbeeController(_connection);
    _matterController = new MatterController(_connection);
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
    CleanupDBus();
}

bool DeviceManager::InitializeDBus() {
    _dbusSkeleton = jivi_device_manager_skeleton_new();
    if (!_dbusSkeleton) {
        ERROR("Failed to create JiviDeviceManager skeleton");
        return false;
    }

    // 메서드 핸들러 연결
    g_signal_connect(_dbusSkeleton, "handle-get-device-id-path-list",
                     G_CALLBACK(OnGetDeviceIdPathList), this);
    g_signal_connect(_dbusSkeleton, "handle-request-device-remove",
                     G_CALLBACK(OnRequestDeviceRemove), this);
    g_signal_connect(_dbusSkeleton, "handle-request-set-device-name",
                     G_CALLBACK(OnRequestSetDeviceName), this);

    GError* error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton),
                                          _connection,
                                          DEVICE_MANAGER_DBUS_PATH,
                                          &error)) {
        ERROR("Failed to export DeviceManager DBus interface: %s", error->message);
        g_error_free(error);
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
        return false;
    }

    LOG("DeviceManager DBus interface exported at %s", DEVICE_MANAGER_DBUS_PATH);
    return true;
}

void DeviceManager::CleanupDBus() {
    if (_dbusSkeleton) {
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton));
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
    }
}

void DeviceManager::RestoreBackup() {
    // deviceId, deviceName 데이터를 읽어와서 _deviceIdNameMap에 저장
    _deviceIdNameMap = _deviceDAO.ReadAllDevicesIdName();
}

std::map<std::string, std::string> DeviceManager::GetDeviceIdPathMap() {
    std::map<std::string, std::string> deviceIdPathMap;
    for (const auto& [deviceId, deviceName] : _deviceIdNameMap) {
        deviceIdPathMap[deviceId] = GetDeviceDbusPath(deviceId);
    }
    return deviceIdPathMap;
}

std::string DeviceManager::GetDeviceDbusPath(const std::string& deviceId) {
    return std::string(DEVICE_DBUS_PATH_PREFIX) + deviceId;
}

void DeviceManager::DeviceAdded(const std::string& deviceId) {
    _deviceIdNameMap[deviceId] = deviceId;
    _deviceDAO.InsertOrUpdateDeviceIdName(deviceId, deviceId);
    EmitDeviceAdded(deviceId, GetDeviceDbusPath(deviceId));
}

void DeviceManager::DeviceRemoved(const std::string& deviceId) {
    std::string devicePath = GetDeviceDbusPath(deviceId);
    _deviceIdNameMap.erase(deviceId);
    _deviceDAO.DeleteDevice(deviceId);
    EmitDeviceRemoved(deviceId, devicePath);
}

void DeviceManager::EmitDeviceAdded(const std::string& deviceId, const std::string& devicePath) {
    if (_dbusSkeleton) {
        LOG("EmitDeviceAdded: %s, %s", deviceId.c_str(), devicePath.c_str());
        jivi_device_manager_emit_device_added(JIVI_DEVICE_MANAGER(_dbusSkeleton),
                                              deviceId.c_str(), devicePath.c_str());
    }
}

void DeviceManager::EmitDeviceRemoved(const std::string& deviceId, const std::string& devicePath) {
    if (_dbusSkeleton) {
        LOG("EmitDeviceRemoved: %s, %s", deviceId.c_str(), devicePath.c_str());
        jivi_device_manager_emit_device_removed(JIVI_DEVICE_MANAGER(_dbusSkeleton),
                                                deviceId.c_str(), devicePath.c_str());
    }
}

void DeviceManager::EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName) {
    if (_dbusSkeleton) {
        LOG("EmitDeviceRenamed: %s, %s", deviceId.c_str(), deviceName.c_str());
        jivi_device_manager_emit_device_renamed(JIVI_DEVICE_MANAGER(_dbusSkeleton),
                                                deviceId.c_str(), deviceName.c_str());
    }
}

Json::Value DeviceManager::GetDeviceInfoJson(const std::string& deviceIdOrName) {
    Json::Value deviceInfoJson;
    Device* device = GetDevice(deviceIdOrName);
    if (device != nullptr) {
        deviceInfoJson = device->GetDeviceInfoJson();
        deviceInfoJson["deviceName"] = _deviceIdNameMap[device->GetDeviceId()];
        deviceInfoJson["resultCode"] = dbus::ResultCode::SUCCESS;
    } else {
        deviceInfoJson["resultCode"] = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    return deviceInfoJson;
}

Json::Value DeviceManager::GetDeviceStateJson(const std::string& deviceIdOrName) {
    Json::Value deviceStateJson;
    Device* device = GetDevice(deviceIdOrName);
    if (device != nullptr) {
        deviceStateJson = device->GetDeviceStateJson();
        deviceStateJson["deviceName"] = _deviceIdNameMap[device->GetDeviceId()];
        deviceStateJson["resultCode"] = static_cast<int>(dbus::ResultCode::SUCCESS);
    } else {
        deviceStateJson["resultCode"] = static_cast<int>(dbus::ResultCode::DEVICE_NOT_FOUND);
    }
    return deviceStateJson;
}

dbus::ResultCode DeviceManager::RemoveDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* targetDevice = GetDevice(deviceIdOrName);
    if (targetDevice != nullptr) {
        std::string deviceId = targetDevice->GetDeviceId();
        dbus::ControllerTask task;
        task.type = dbus::ControllerTaskType::RemoveDevice;
        task.data = dbus::RemoveDeviceInput{deviceId, forceRemove, block};
        if (targetDevice->GetProtocolType() == "Zigbee") {
            _zigbeeController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        } else if (targetDevice->GetProtocolType() == "Matter") {
            _matterController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        } else {
            result = dbus::ResultCode::DEVICE_NOT_FOUND;
        }
    } else {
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
    for (const auto& [devId, devName] : _deviceIdNameMap) {
        if (devId == deviceIdOrName) {
            deviceId = devId;
            break;
        } else if (devName == deviceIdOrName) {
            deviceId = devId;
            nameFound++;
        }
    }

    if (deviceId.empty() && nameFound > 1) {
        // TODO [검토] : 여러개의 deviceName이 일치하는 경우 처리할지 설계 검토 필요. 중복 deviceName을 가능하게 할지?
    }

    if (!deviceId.empty()) {
        Device* device = nullptr;
        device = _zigbeeController->GetDevice(deviceId);
        if (device != nullptr) return device;
        // TODO : Matter Device 추가.
        // device = _matterController->GetDevice(deviceId);
        // if(device != nullptr) return device;
    }
    return nullptr;
}

dbus::ResultCode DeviceManager::RequestSetDevice(const std::string& deviceIdOrName, const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    Device* device = GetDevice(deviceIdOrName);
    if (device != nullptr) {
        dbus::ControllerTask task;
        task.type = dbus::ControllerTaskType::SetDevice;
        task.data = dbus::SetDeviceInput{device->GetDeviceId(), requestJson};
        if (device->GetProtocolType() == "Zigbee") {
            _zigbeeController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        } else if (device->GetProtocolType() == "Matter") {
            _matterController->AddTask(task);
            result = dbus::ResultCode::RECEIVED;
        } else {
            result = dbus::ResultCode::DEVICE_NOT_FOUND;
        }
    } else {
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::GetResultCodeString(result).c_str());
    return result;
}

dbus::ResultCode DeviceManager::SetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    dbus::ResultCode result = dbus::ResultCode::DEVICE_NOT_FOUND;
    if (_deviceIdNameMap.find(deviceId) != _deviceIdNameMap.end()) {
        if (_deviceIdNameMap[deviceId] != deviceName) {
            _deviceIdNameMap[deviceId] = deviceName;
            EmitDeviceRenamed(deviceId, deviceName);
            _deviceDAO.InsertOrUpdateDeviceIdName(deviceId, deviceName);
            result = dbus::ResultCode::SUCCESS;
        } else {
            result = dbus::ResultCode::SUCCESS;
        }
    } else {
        result = dbus::ResultCode::DEVICE_NOT_FOUND;
    }
    TEST("result: %s", dbus::GetResultCodeString(result).c_str());
    return result;
}

// DBus 메서드 핸들러 구현
gboolean DeviceManager::OnGetDeviceIdPathList(JiviDeviceManager* object,
                                              GDBusMethodInvocation* invocation,
                                              gpointer user_data) {
    auto* self = static_cast<DeviceManager*>(user_data);
    LOG("[DBus] GetDeviceIdPathList called");

    std::map<std::string, std::string> deviceIdPathMap = self->GetDeviceIdPathMap();
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{ss}"));
    for (const auto& pair : deviceIdPathMap) {
        g_variant_builder_add(&builder, "{ss}", pair.first.c_str(), pair.second.c_str());
    }
    GVariant* variant = g_variant_builder_end(&builder);
    jivi_device_manager_complete_get_device_id_path_list(object, invocation, variant);
    return TRUE;
}

gboolean DeviceManager::OnRequestDeviceRemove(JiviDeviceManager* object,
                                              GDBusMethodInvocation* invocation,
                                              const gchar* deviceId,
                                              gboolean forceRemove,
                                              gboolean block,
                                              gpointer user_data) {
    auto* self = static_cast<DeviceManager*>(user_data);
    LOG("[DBus] RequestDeviceRemove called with: %s, %d, %d", deviceId, forceRemove, block);

    int32_t resultCode = self->RemoveDevice(std::string(deviceId), forceRemove, block);
    jivi_device_manager_complete_request_device_remove(object, invocation, resultCode);
    return TRUE;
}

gboolean DeviceManager::OnRequestSetDeviceName(JiviDeviceManager* object,
                                               GDBusMethodInvocation* invocation,
                                               const gchar* deviceId,
                                               const gchar* deviceName,
                                               gpointer user_data) {
    auto* self = static_cast<DeviceManager*>(user_data);
    LOG("[DBus] RequestSetDeviceName called with: %s, %s", deviceId, deviceName);

    int32_t resultCode = self->SetDeviceName(std::string(deviceId), std::string(deviceName));
    jivi_device_manager_complete_request_set_device_name(object, invocation, resultCode);
    return TRUE;
}
