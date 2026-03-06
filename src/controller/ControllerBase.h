#pragma once

#include <string>
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <memory>
#include <sdbus-c++/sdbus-c++.h>
#include "shared_core/dbus/devicemanager/server/DeviceManager.Controller-glue.h"
#include "shared_core/common/result_code.h"
#include "controller/device/DeviceBase.h"
#include "shared_core/common/util/log.h"

/** com.jivi.DeviceManager.Controller DBus 인터페이스 구현 (Zigbee/Matter 공통).
 *  sdbus::AdaptorInterfaces 사용으로 IObject 생성/초기화를 라이브러리에서 처리. */
class ControllerBase : public sdbus::AdaptorInterfaces<com::jivi::DeviceManager::Controller_adaptor> {
public:
    // Device Map 변경 시 DeviceManager에게 알림하는 콜백
    using DeviceAddRemoveCallback = std::function<void(const std::string& deviceId)>;

    ControllerBase(sdbus::IConnection& connection, const std::string& dbusObjectPath);
    virtual ~ControllerBase();

    static bool SetCallback(DeviceAddRemoveCallback deviceAddCallback, DeviceAddRemoveCallback deviceRemoveCallback);
    static void SetDeviceIdNameMap(std::map<std::string, std::string>* deviceIdNameMap);
    static void UpdateDeviceName(const std::string& deviceId, const std::string& deviceName);

    // DBus 시그널 emit
    void EmitPairingCountdown(int32_t countdownSec);
    void EmitControllerStateChanged(bool state);

protected:
    // DeviceManager에서 관리하는 deviceId, deviceName 데이터
    static std::map<std::string, std::string>* _deviceIdNameMap;
    // Device 추가 시 자식 클래스에서 호출해야 함
    void DeviceAdded(const std::string& deviceId);
    // Device 삭제 시 자식 클래스에서 호출해야 함
    void DeviceRemoved(const std::string& deviceId);

    // ControllerBase 의 _workerThread 구동용
    std::thread _workerThread;
    bool _running = false;

    sdbus::IConnection* _connection;
    std::string _dbusObjectPath;

    // DBus adaptor 가상 함수 (com.jivi.DeviceManager.Controller)
    int32_t StartPairing(const int32_t& time) override;
    int32_t StopPairing() override;

    // DBus 메서드 핸들러 (자식 클래스에서 구현)
    virtual core::ResultCode OnStartPairing(int32_t time) = 0;
    virtual core::ResultCode OnStopPairing() = 0;

private:
    // 새로운 Device 추가되었을 때 호출됨. DeviceManager에게 알림. SetCallback에서 할당.
    static DeviceAddRemoveCallback _deviceAddCallback;
    // Device 삭제되었을 때 호출됨. DeviceManager에게 알림. SetCallback에서 할당.
    static DeviceAddRemoveCallback _deviceRemoveCallback;
};
