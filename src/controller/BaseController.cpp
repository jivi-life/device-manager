#include "controller/BaseController.h"

// static 멤버 변수 초기화
std::map<std::string, std::string>* BaseController::_deviceIdNameMap = nullptr;
BaseController::DeviceAddRemoveCallback BaseController::_deviceAddCallback = nullptr;
BaseController::DeviceAddRemoveCallback BaseController::_deviceRemoveCallback = nullptr;

BaseController::BaseController(GDBusConnection* connection, const std::string& dbusObjectPath)
    : _connection(connection), _dbusSkeleton(nullptr), _dbusObjectPath(dbusObjectPath) {
    if (!InitializeDBus()) {
        ERROR("Failed to initialize DBus for Controller at %s", dbusObjectPath.c_str());
    }
}

BaseController::~BaseController() {
    StopWorkerThread();
    CleanupDBus();
}

bool BaseController::InitializeDBus() {
    _dbusSkeleton = jivi_device_manager_controller_skeleton_new();
    if (!_dbusSkeleton) {
        ERROR("Failed to create JiviDeviceManagerController skeleton");
        return false;
    }

    // 메서드 핸들러 연결
    g_signal_connect(_dbusSkeleton, "handle-start-pairing",
                     G_CALLBACK(OnHandleStartPairing), this);
    g_signal_connect(_dbusSkeleton, "handle-stop-pairing",
                     G_CALLBACK(OnHandleStopPairing), this);

    GError* error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton),
                                          _connection,
                                          _dbusObjectPath.c_str(),
                                          &error)) {
        ERROR("Failed to export Controller DBus interface at %s: %s", 
              _dbusObjectPath.c_str(), error->message);
        g_error_free(error);
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
        return false;
    }

    LOG("Controller DBus interface exported at %s", _dbusObjectPath.c_str());
    return true;
}

void BaseController::CleanupDBus() {
    if (_dbusSkeleton) {
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton));
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
    }
}

void BaseController::EmitPairingCountdown(int32_t countdownSec) {
    if (_dbusSkeleton) {
        LOG("EmitPairingCountdown: %d", countdownSec);
        jivi_device_manager_controller_emit_pairing_countdown(
            JIVI_DEVICE_MANAGER_CONTROLLER(_dbusSkeleton), countdownSec);
    }
}

void BaseController::EmitControllerStateChanged(bool state) {
    if (_dbusSkeleton) {
        LOG("EmitControllerStateChanged: %d", state);
        jivi_device_manager_controller_emit_controller_state_changed(
            JIVI_DEVICE_MANAGER_CONTROLLER(_dbusSkeleton), state);
    }
}

bool BaseController::SetCallback(DeviceAddRemoveCallback deviceAddCallback, DeviceAddRemoveCallback deviceRemoveCallback) {
    _deviceAddCallback = deviceAddCallback;
    _deviceRemoveCallback = deviceRemoveCallback;

    if (_deviceAddCallback == nullptr || _deviceRemoveCallback == nullptr) {
        ERROR("Failed to set callback");
        return false;
    }
    return true;
}

void BaseController::SetDeviceIdNameMap(std::map<std::string, std::string>* deviceIdNameMap) {
    _deviceIdNameMap = deviceIdNameMap;
}

void BaseController::DeviceAdded(const std::string& deviceId) {
    if (_deviceAddCallback) {
        _deviceAddCallback(deviceId);
    }
}

void BaseController::DeviceRemoved(const std::string& deviceId) {
    if (_deviceRemoveCallback) {
        _deviceRemoveCallback(deviceId);
    }
}

void BaseController::StartWorkerThread() {
    _running = true;
    _workerThread = std::thread([this]() {
        while (_running) {
            dbus::ControllerTask task;
            {
                std::unique_lock<std::mutex> lock(_taskQueueMutex);
                _taskQueueCondVar.wait(lock, [this]() {
                    return !_running || !_taskQueue.empty();
                });

                if (!_running && _taskQueue.empty()) {
                    break;
                }

                if (!_taskQueue.empty()) {
                    task = _taskQueue.front();
                    _taskQueue.pop();
                }
            }

            HandleTask(task);
        }
    });
}

void BaseController::StopWorkerThread() {
    if (_running) {
        _running = false;
        _taskQueueCondVar.notify_all();
        if (_workerThread.joinable()) {
            _workerThread.join();
        }
    }
    LOG("Worker thread stopped");
}

void BaseController::AddTask(dbus::ControllerTask task) {
    std::unique_lock<std::mutex> lock(_taskQueueMutex);
    _taskQueue.push(task);
    _taskQueueCondVar.notify_one();
}

// DBus 메서드 핸들러 구현
gboolean BaseController::OnHandleStartPairing(JiviDeviceManagerController* object,
                                              GDBusMethodInvocation* invocation,
                                              gint time,
                                              gpointer user_data) {
    auto* self = static_cast<BaseController*>(user_data);
    LOG("[DBus] StartPairing called with time: %d", time);

    int32_t resultCode = self->OnStartPairing(time);
    jivi_device_manager_controller_complete_start_pairing(object, invocation, resultCode);
    return TRUE;
}

gboolean BaseController::OnHandleStopPairing(JiviDeviceManagerController* object,
                                             GDBusMethodInvocation* invocation,
                                             gpointer user_data) {
    auto* self = static_cast<BaseController*>(user_data);
    LOG("[DBus] StopPairing called");

    int32_t resultCode = self->OnStopPairing();
    jivi_device_manager_controller_complete_stop_pairing(object, invocation, resultCode);
    return TRUE;
}
