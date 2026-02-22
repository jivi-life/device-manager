#pragma once

#include <map>
#include <variant>
#include <sdbus-c++/sdbus-c++.h>
#include "shared_core/common/dbus_defs.h"
#include "controller/ControllerBase.h"
#include "shared_core/common/util/log.h"

#define MATTER_CONTROLLER_DBUS_PATH "/com/jivi/DeviceManager/MatterController"

class MatterController : public ControllerBase {
public:
    MatterController(sdbus::IConnection& connection);
    ~MatterController();
    
    dbus::ResultCode RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
protected:
    dbus::ResultCode OnStartPairing(int32_t time) override;
    dbus::ResultCode OnStopPairing() override;

private:
    dbus::ResultCode StartPairing(const std::string& setupPayload);
    dbus::ResultCode StopMatterPairing();

};
