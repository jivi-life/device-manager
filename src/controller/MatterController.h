#ifndef MATTER_CONTROLLER_H
#define MATTER_CONTROLLER_H

#include <map>
#include "dbus/DBusSender.h"
#include "dbus/dbus_defs.h"
#include "controller/ControllerBase.h"
#include "util/log.h"
#include "controller/database/MatterStorage.h"
#include "controller/matter/MatterBDXTransferServer.h"
#include "controller/matter/MatterSetupPayloadParser.h"
#include "controller/matter/MatterPairing.h"

#include <lib/support/CodeUtils.h>

#include <crypto/PersistentStorageOperationalKeystore.h>
#include <credentials/PersistentStorageOpCertStore.h>
#include <crypto/RawKeySessionKeystore.h>
#include <credentials/GroupDataProviderImpl.h>
#include <credentials/attestation_verifier/DefaultDeviceAttestationVerifier.h>
#include <controller/CHIPDeviceControllerFactory.h>

// example
#include <controller/ExampleOperationalCredentialsIssuer.h>

class MatterController : public Controller {
public:
    MatterController(const std::map<std::string, std::string>& deviceIdNameMap
            , DeviceAddRemoveCallback addCallback
            , DeviceAddRemoveCallback removeCallback);
    ~MatterController();

    CHIP_ERROR init();
    
    // Matter Device join 허용 메소드
    dbus::ResultCode startPairing(const std::string& inSetupPayload);
    dbus::ResultCode stopPairing();

    // Matter Device 추가/삭제 메소드
    void deviceAdded(const std::string& deviceId);
    dbus::ResultCode deviceRemoved(const std::string& deviceId);
    
    CHIP_ERROR InitializeCommissioner(chip::FabricId fabricId);
    // TODO : DBus method 추가
    dbus::ResultCode ParseSetupPayload(const std::string& inSetupPayload);
    
private:
    MatterStorage _persistentStorage;
    chip::PersistentStorageOperationalKeystore _operationalKeystore;
    chip::Credentials::PersistentStorageOpCertStore _opCertStore;
    static chip::Crypto::RawKeySessionKeystore s_sessionKeystore;
    static chip::Credentials::GroupDataProviderImpl s_groupDataProvider;
    static const chip::Credentials::AttestationTrustStore * s_trustStore;
    
    // DeviceControllerFactory 관련 멤버 추가
    // std::unique_ptr<chip::Credentials::GroupDataProviderImpl> _groupDataProvider;
    // std::unique_ptr<chip::SessionResumptionStorage> _sessionResumptionStorage;
    
    // Commissioner 인스턴스
    static std::map<chip::FabricId, std::unique_ptr<chip::Controller::DeviceCommissioner>> s_commissioners;
    
    // Commissioner 설정을 위한 상수
    static constexpr chip::VendorId kVendorId = chip::VendorId::TestVendor1;
    static constexpr uint16_t kMaxGroupsPerFabric = 50;
    static constexpr uint16_t kMaxGroupKeysPerFabric = 25;

    // // example
    chip::Controller::ExampleOperationalCredentialsIssuer _exampleOperationalCredentialsIssuer;

};

#endif
