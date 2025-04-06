#ifndef MATTER_CONTROLLER_H
#define MATTER_CONTROLLER_H

#include <map>
#include "dbus/DBusSender.h"
#include "dbus/dbus_defs.h"
#include "controller/ControllerBase.h"
#include "util/log.h"
// #include "controller/database/MatterStorage.h"
// example
// #include <controller/ExampleOperationalCredentialsIssuer.h>

class MatterController : public Controller {
public:
    MatterController(const std::map<std::string, std::string>& deviceIdNameMap
            , DeviceAddRemoveCallback addCallback
            , DeviceAddRemoveCallback removeCallback);
    ~MatterController();

    void init();
    
    // Matter Device join 허용 메소드
    dbus::ResultCode startPermitJoin(const int32_t& time) override;
    dbus::ResultCode stopPermitJoin() override;

    // Matter Device 추가/삭제 메소드
    void deviceAdded(const std::string& deviceId);
    dbus::ResultCode deviceRemoved(const std::string& deviceId);
    
private:
    // MatterStorage& _storage = MatterStorage::GetInstance();
    
    // // DeviceControllerFactory 관련 멤버 추가
    // std::unique_ptr<chip::Credentials::GroupDataProviderImpl> _groupDataProvider;
    // std::unique_ptr<chip::SessionResumptionStorage> _sessionResumptionStorage;
    
    // // Commissioner 인스턴스
    // chip::Controller::DeviceCommissioner _commissioner;
    
    // 초기화 관련 메서드
    // CHIP_ERROR InitDeviceControllerFactory();

    // example
    // chip::Controller::ExampleOperationalCredentialsIssuer _exampleOperationalCredentialsIssuer;

};

#endif
