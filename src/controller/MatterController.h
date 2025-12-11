#pragma once

#include <map>
#include <variant>
#include <gio/gio.h>
#include "common/dbus/dbus_defs.h"
#include "controller/BaseController.h"
#include "common/util/log.h"

#define MATTER_CONTROLLER_DBUS_PATH "/com/jivi/DeviceManager/MatterController"

class MatterController : public BaseController {
public:
    MatterController(GDBusConnection* connection);
    ~MatterController();
    
protected:
    void HandleTask(const dbus::ControllerTask& task) override;
    dbus::ResultCode OnStartPairing(int32_t time) override;
    dbus::ResultCode OnStopPairing() override;

private:
    // Matter Device pairing 메소드
    dbus::ResultCode StartPairing(const std::string& setupPayload);
    dbus::ResultCode StopPairing();

    void SetDevice(const std::string& deviceId, const std::string& setCommandJson);
    void RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
};
