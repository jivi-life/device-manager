#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <string>
#include <functional>
#include "dbus/dbus_defs.h"
#include "controller/device/DeviceBase.h"

class Controller {
public:
    // Device Map 변경 콜백
    using DeviceAddRemoveCallback = std::function<void(const std::string& deviceId)>;

    Controller(const std::map<std::string, std::string>& deviceIdNameMap
            , DeviceAddRemoveCallback addCallback
            , DeviceAddRemoveCallback removeCallback) 
        : _deviceIdNameMap(deviceIdNameMap)
        , _deviceAddCallback(addCallback)
        , _deviceRemoveCallback(removeCallback)
    {}
    virtual ~Controller() = default;

    // Device join 허용 메소드
    virtual dbus::ResultCode startPermitJoin(const int32_t& time) = 0;
    virtual dbus::ResultCode stopPermitJoin() = 0;

protected:
    const std::map<std::string, std::string>& _deviceIdNameMap; // DeviceManager에서 관리하는 deviceId, deviceName 데이터
    DeviceAddRemoveCallback _deviceAddCallback; // 새로운 Device 추가되었을때 호출.
    DeviceAddRemoveCallback _deviceRemoveCallback; // Device 삭제되었을때 호출.
};

#endif // CONTROLLER_H