#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/util/log.h"
#include "jivi_core/http/SseBroadcaster.h"
#include "device/DeviceBase.h"

class ControllerBase {
public:
    using DeviceAddRemoveCallback = std::function<void(const std::string& deviceId)>;

    explicit ControllerBase(const std::string& protocol);
    virtual ~ControllerBase();

    static bool SetCallback(DeviceAddRemoveCallback deviceAddCallback, DeviceAddRemoveCallback deviceRemoveCallback);
    static void SetDeviceIdNameMap(std::map<std::string, std::string>* deviceIdNameMap);
    static void UpdateDeviceName(const std::string& deviceId, const std::string& deviceName);
    static void SetBroadcaster(jivi::http::SseBroadcaster* broadcaster);
    static jivi::http::SseBroadcaster* GetBroadcaster() { return _broadcaster; }

    void EmitPairingCountdown(int32_t countdownSec);
    void EmitControllerStateChanged(bool state);

    core::ResultCode StartPairing(int32_t time) { return OnStartPairing(time); }
    core::ResultCode StopPairing() { return OnStopPairing(); }

protected:
    static std::map<std::string, std::string>* _deviceIdNameMap;
    static jivi::http::SseBroadcaster*         _broadcaster;

    void DeviceAdded(const std::string& deviceId);
    void DeviceRemoved(const std::string& deviceId);

    std::thread _workerThread;
    bool _running = false;

    std::string _protocol; // "Zigbee" or "Matter"

    virtual core::ResultCode OnStartPairing(int32_t time) = 0;
    virtual core::ResultCode OnStopPairing() = 0;

private:
    static DeviceAddRemoveCallback _deviceAddCallback;
    static DeviceAddRemoveCallback _deviceRemoveCallback;
};
