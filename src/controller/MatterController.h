#pragma once

#include <map>
#include <variant>
#include <sdbus-c++/sdbus-c++.h>
#include "shared_core/common/result_code.h"
#include "controller/ControllerBase.h"
#include "shared_core/common/util/log.h"

#define MATTER_CONTROLLER_DBUS_PATH "/com/jivi/DeviceManager/MatterController"

class MatterController : public ControllerBase {
public:
    MatterController(sdbus::IConnection& connection);
    ~MatterController();

    core::ResultCode RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
protected:
    core::ResultCode OnStartPairing(int32_t time) override;
    core::ResultCode OnStopPairing() override;

private:
    core::ResultCode StartPairing(const std::string& setupPayload);
    core::ResultCode StopMatterPairing();

};
