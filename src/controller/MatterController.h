#pragma once

#include <map>
#include "jivi_core/common/result_code.h"
#include "controller/ControllerBase.h"
#include "jivi_core/common/util/log.h"

class MatterController : public ControllerBase {
public:
    MatterController();
    ~MatterController();

    core::ResultCode RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
protected:
    core::ResultCode OnStartPairing(int32_t time) override;
    core::ResultCode OnStopPairing() override;

private:
    core::ResultCode StartPairingWithPayload(const std::string& setupPayload);
    core::ResultCode StopMatterPairing();

};
