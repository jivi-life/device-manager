#include "controller/BaseController.h"

// static 멤버 변수 초기화
std::map<std::string, std::string>* BaseController::_deviceIdNameMap = nullptr;
BaseController::DeviceAddRemoveCallback BaseController::_deviceAddCallback = nullptr;
BaseController::DeviceAddRemoveCallback BaseController::_deviceRemoveCallback = nullptr;

BaseController::BaseController() {
}

BaseController::~BaseController() {
    StopWorkerThread();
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
        _workerThread.join();
    }
    LOG("Worker thread stopped");
}

void BaseController::AddTask(dbus::ControllerTask task) {
    std::unique_lock<std::mutex> lock(_taskQueueMutex);
    _taskQueue.push(task);
    _taskQueueCondVar.notify_one();
}
