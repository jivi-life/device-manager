#pragma once

#include <string>
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include "common/dbus/dbus_defs.h"
#include "controller/device/DeviceBase.h"
#include "common/util/log.h"

class BaseController {
public:
    // Device Map 변경 콜백
    using DeviceAddRemoveCallback = std::function<void(const std::string& deviceId)>;

    BaseController();
    virtual ~BaseController();

    static bool SetCallback(DeviceAddRemoveCallback deviceAddCallback, DeviceAddRemoveCallback deviceRemoveCallback);
    static void SetDeviceIdNameMap(std::map<std::string, std::string>* deviceIdNameMap);

    void StartWorkerThread();
    void StopWorkerThread();
    void AddTask(dbus::ControllerTask task);

protected:
    // DeviceManager에서 관리하는 deviceId, deviceName 데이터
    static std::map<std::string, std::string>* _deviceIdNameMap;
    // Device 추가시 자식 클래스에서 호출해야 함
    void DeviceAdded(const std::string& deviceId);
    // Device 삭제시 자식 클래스에서 호출해야 함
    void DeviceRemoved(const std::string& deviceId);

    // BaseController 의 _workerThread 구동하면서 호출함
    virtual void HandleTask(const dbus::ControllerTask& task) = 0;
    std::thread _workerThread;
    std::queue<dbus::ControllerTask> _taskQueue;
    std::mutex _taskQueueMutex;
    std::condition_variable _taskQueueCondVar;
    bool _running = false;

private:
    // 새로운 Device 추가되었을때 호출됨. DeviceManager에게 알림용도. SetCallback 에서 할당함.
    static DeviceAddRemoveCallback _deviceAddCallback;
    // Device 삭제되었을때 호출됨. DeviceManager에게 알림용도. SetCallback 에서 할당함.
    static DeviceAddRemoveCallback _deviceRemoveCallback;
};