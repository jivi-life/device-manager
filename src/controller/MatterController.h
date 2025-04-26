#ifndef MATTER_CONTROLLER_H
#define MATTER_CONTROLLER_H

#include <map>
#include "dbus/DBusSender.h"
#include "dbus/dbus_defs.h"
#include "controller/ControllerBase.h"
#include "util/log.h"
#include "controller/database/MatterStorage.h"
#include "matter/MatterSetupPayloadParser.h"
#include "matter/common/MatterCommand.h"
#include "matter/MatterPairing.h"

#include <lib/support/CodeUtils.h>

class MatterController : public Controller, public MatterCommand {
public:
    MatterController(const std::map<std::string, std::string>& deviceIdNameMap
            , DeviceAddRemoveCallback addCallback
            , DeviceAddRemoveCallback removeCallback);
    ~MatterController();
    
    // Matter Device join 허용 메소드
    dbus::ResultCode startPairing(const std::string& inSetupPayload);
    dbus::ResultCode stopPairing();

    // Matter Device 추가/삭제 메소드
    void deviceAdded(const std::string& deviceId);
    dbus::ResultCode deviceRemoved(const std::string& deviceId);
    
    // Setup Payload 파싱 메소드: 테스트용도로 필요하고 없어도 될것같음. 나중에 제거 TODO
    dbus::ResultCode ParseSetupPayload(const std::string& inSetupPayload);
    
protected:
    CHIP_ERROR RunMatterCommand() override;
    chip::System::Clock::Timeout GetWaitDuration() const override;
private:
};

#endif
