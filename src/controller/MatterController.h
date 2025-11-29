#pragma once

#include <map>
#include <variant>
#include "dbus/DBusSignalEmitter.h"
#include "common/dbus/dbus_defs.h"
#include "controller/BaseController.h"
#include "common/util/log.h"

class MatterController : public BaseController {
public:
    MatterController();
    ~MatterController();
    
    // Matter Device pairing 메소드
    dbus::ResultCode StartPairing(const std::string& setupPayload);
    dbus::ResultCode StopPairing();

    // Matter Device 추가/삭제 메소드
    void DeviceAdded(const std::string& deviceId);
    dbus::ResultCode DeviceRemoved(const std::string& deviceId);
    
protected:
    void HandleTask(const dbus::ControllerTask& task) override;

private:
    void SetDevice(const std::string& deviceId, const std::string& setCommandJson);
    void RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
};
