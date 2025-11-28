#ifndef MATTER_CONTROLLER_H
#define MATTER_CONTROLLER_H

#include <map>
#include <variant>
#include "dbus/DBusSignalEmitter.h"
#include "common/dbus/dbus_defs.h"
#include "controller/BaseController.h"
#include "common/util/log.h"
#include "controller/database/MatterStorage.h"
#include "matter/MatterSetupPayloadParser.h"
#include "matter/common/MatterCommand.h"
#include "matter/MatterPairing.h"

#include <lib/support/CodeUtils.h>

class MatterController : public BaseController, public MatterCommand {
public:
    MatterController();
    ~MatterController();
    
    // Matter Device join 허용 메소드
    dbus::ResultCode StartPairing(const std::string& inSetupPayload);
    dbus::ResultCode StopPairing();

    // Matter Device 추가/삭제 메소드
    void DeviceAdded(const std::string& deviceId);
    dbus::ResultCode DeviceRemoved(const std::string& deviceId);
    
    // Setup Payload 파싱 메소드: 테스트용도로 필요하고 없어도 될것같음. 나중에 제거 TODO
    dbus::ResultCode ParseSetupPayload(const std::string& inSetupPayload);
    
protected:
    void HandleTask(const dbus::ControllerTask& task) override;
    CHIP_ERROR RunMatterCommand() override;
    chip::System::Clock::Timeout GetWaitDuration() const override;
private:
    void SetDevice(const std::string& deviceId, const std::string& setCommandJson);
    void RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block);
};

#endif
