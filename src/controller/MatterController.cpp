#include "controller/MatterController.h"

using DeviceControllerFactory = chip::Controller::DeviceControllerFactory;

chip::Crypto::RawKeySessionKeystore MatterController::s_sessionKeystore;
chip::Credentials::GroupDataProviderImpl MatterController::s_groupDataProvider;
std::map<chip::FabricId, std::unique_ptr<chip::Controller::DeviceCommissioner>> MatterController::s_commissioners;

const chip::Credentials::AttestationTrustStore * MatterController::s_trustStore = nullptr;

MatterController::MatterController(const std::map<std::string, std::string>& deviceIdNameMap
        , DeviceAddRemoveCallback addCallback
        , DeviceAddRemoveCallback removeCallback)
    : Controller(deviceIdNameMap, addCallback, removeCallback)
{
    init();
}

MatterController::~MatterController() {
    delete s_trustStore;
    s_trustStore = nullptr;

    for (auto& commissioner : s_commissioners) {
        commissioner.second->Shutdown();
    }
}

CHIP_ERROR MatterController::init() {
    TEST("MatterController init");

    CHIP_ERROR err = CHIP_NO_ERROR;
    err = chip::Platform::MemoryInit();
    // VerifyOrExit(err == CHIP_NO_ERROR, ERROR("Init Memory failure: %s", chip::ErrorStr(err)));
    
    ReturnLogErrorOnFailure(_persistentStorage.Init());
    ReturnLogErrorOnFailure(_operationalKeystore.Init(&_persistentStorage));
    ReturnLogErrorOnFailure(_opCertStore.Init(&_persistentStorage));

    chip::Controller::FactoryInitParams factoryInitParams;

    factoryInitParams.fabricIndependentStorage = &_persistentStorage;
    factoryInitParams.operationalKeystore      = &_operationalKeystore;
    factoryInitParams.opCertStore              = &_opCertStore;
    // factoryInitParams.enableServerInteractions = false;
    factoryInitParams.sessionKeystore          = &s_sessionKeystore;

    s_groupDataProvider.SetStorageDelegate(&_persistentStorage);
    s_groupDataProvider.SetSessionKeystore(factoryInitParams.sessionKeystore);
    ReturnLogErrorOnFailure(s_groupDataProvider.Init());
    chip::Credentials::SetGroupDataProvider(&s_groupDataProvider);
    factoryInitParams.groupDataProvider = &s_groupDataProvider;

    factoryInitParams.listenPort = 0;
    ReturnLogErrorOnFailure(DeviceControllerFactory::GetInstance().Init(factoryInitParams));
    
    auto systemState = chip::Controller::DeviceControllerFactory::GetInstance().GetSystemState();
    VerifyOrReturnError(nullptr != systemState, CHIP_ERROR_INCORRECT_STATE);

    auto server = systemState->BDXTransferServer();
    VerifyOrReturnError(nullptr != server, CHIP_ERROR_INCORRECT_STATE);

    server->SetDelegate(&MatterBDXTransferServer::GetInstance());

    // TODO : Matter PAA Certificate 폴더 구성하고 여기서 설정 해줘야 함. https://github.com/zigbee-alliance/distributed-compliance-ledger 에서 구할 수 있는 듯 함.
    s_trustStore = chip::Credentials::GetTestAttestationTrustStore(); // ** TEST 용도임 **
    // ReturnErrorOnFailure(GetAttestationTrustStore(mPaaTrustStorePath.ValueOr(nullptr), &sTrustStore));

    // ReturnLogErrorOnFailure(GetAttestationRevocationDelegate(mDacRevocationSetPath.ValueOr(nullptr), &sRevocationDelegate));

    ReturnLogErrorOnFailure(InitializeCommissioner(chip::kUndefinedFabricId));

    // // After initializing first commissioner, add the additional CD certs once
    // {
    //     const char * cdTrustStorePath = mCDTrustStorePath.ValueOr(nullptr);
    //     if (cdTrustStorePath == nullptr)
    //     {
    //         cdTrustStorePath = getenv(kCDTrustStorePathVariable);
    //     }

    //     auto additionalCdCerts =
    //         chip::Credentials::LoadAllX509DerCerts(cdTrustStorePath, chip::Credentials::CertificateValidationMode::kPublicKeyOnly);
    //     if (cdTrustStorePath != nullptr && additionalCdCerts.size() == 0)
    //     {
    //         ChipLogError(chipTool, "Warning: no CD signing certs found in path: %s, only defaults will be used", cdTrustStorePath);
    //         ChipLogError(chipTool,
    //                      "Please specify a path containing trusted CD verifying key certificates using "
    //                      "the argument [--cd-trust-store-path cd/file/path] "
    //                      "or environment variable [%s=cd/file/path]",
    //                      kCDTrustStorePathVariable);
    //     }
    //     ReturnErrorOnFailure(mCredIssuerCmds->AddAdditionalCDVerifyingCerts(additionalCdCerts));
    // }
    // bool allowTestCdSigningKey = !mOnlyAllowTrustedCdKeys.ValueOr(false);
    // mCredIssuerCmds->SetCredentialIssuerOption(CredentialIssuerCommands::CredentialIssuerOptions::kAllowTestCdSigningKey,
    //                                            allowTestCdSigningKey);

    return CHIP_NO_ERROR;
}

dbus::ResultCode MatterController::startPairing(const std::string& inSetupPayload) {
    TEST("MatterController startPairing %s", inSetupPayload.c_str());
    // pairing code wifi-thread.
    MatterPairing pairing(s_commissioners[chip::kUndefinedFabricId].get());
    CHIP_ERROR err = pairing.StartPairing(1, inSetupPayload);
    if (err != CHIP_NO_ERROR) {
        ERROR("Failed to start pairing: %s", chip::ErrorStr(err));
        return dbus::ResultCode::INVALID_REQUEST;
    }
    TEST("Pairing end");
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode MatterController::stopPairing() {
    TEST("MatterController stopPairing");
    return dbus::ResultCode::SUCCESS;
}

void MatterController::deviceAdded(const std::string& deviceId) {
    TEST("MatterController deviceAdded: %s", deviceId.c_str());
}

dbus::ResultCode MatterController::deviceRemoved(const std::string& deviceId) {
    TEST("MatterController deviceRemoved: %s", deviceId.c_str());
    return dbus::ResultCode::SUCCESS;
}

CHIP_ERROR MatterController::InitializeCommissioner(chip::FabricId fabricId) {
    std::unique_ptr<chip::Controller::DeviceCommissioner> commissioner = std::make_unique<chip::Controller::DeviceCommissioner>();
    chip::Controller::SetupParams commissionerParams;

    // 기본적인 Device Attestation 설정
    commissionerParams.deviceAttestationVerifier = chip::Credentials::GetDefaultDACVerifier(s_trustStore);

    // TODO : 
    _exampleOperationalCredentialsIssuer.Initialize(_persistentStorage);

    // Commissioner 기본 설정
    commissionerParams.controllerVendorId = kVendorId;
    commissionerParams.operationalCredentialsDelegate = &_exampleOperationalCredentialsIssuer;
    // commissionerParams.operationalKeypair = chip::Credentials::GetTestOperationalKeystore();
    // commissionerParams.controllerRCAC = chip::ByteSpan();
    // commissionerParams.controllerICAC = chip::ByteSpan();
    // commissionerParams.controllerNOC = chip::ByteSpan();

    // 다중 Commissioner 허용
    // commissionerParams.permitMultiControllerFabrics = true;

    ReturnLogErrorOnFailure(DeviceControllerFactory::GetInstance().SetupCommissioner(commissionerParams, *(commissioner.get())));

    // Group Data 초기화 (IPK 포함)
    chip::FabricIndex fabricIndex = commissioner->GetFabricIndex();
    // uint8_t compressed_fabric_id[sizeof(uint64_t)];
    // chip::MutableByteSpan compressed_fabric_id_span(compressed_fabric_id);
    // ReturnLogErrorOnFailure(commissioner->GetCompressedFabricIdBytes(compressed_fabric_id_span));

    // ReturnLogErrorOnFailure(chip::GroupTesting::InitData(&s_groupDataProvider, fabricIndex, compressed_fabric_id_span));

    // // 기본 IPK 설정
    // chip::ByteSpan defaultIpk = chip::GroupTesting::DefaultIpkValue::GetDefaultIpk();
    // ReturnLogErrorOnFailure(
    //     chip::Credentials::SetSingleIpkEpochKey(&s_groupDataProvider, fabricIndex, defaultIpk, compressed_fabric_id_span));

    s_commissioners[fabricId] = std::move(commissioner);
    TEST("Fabric Id: %d, index: %d", fabricId, fabricIndex);
    return CHIP_NO_ERROR;
}

dbus::ResultCode MatterController::ParseSetupPayload(const std::string& inSetupPayload) {
    chip::SetupPayload setupPayload;
    MatterSetupPayloadParser parser;
    CHIP_ERROR err = parser.ParseSetupPayload(inSetupPayload, setupPayload);
    if (err != CHIP_NO_ERROR) {
        ERROR("Failed to parse setup payload: %s", chip::ErrorStr(err));
        return dbus::ResultCode::INVALID_REQUEST;
    }
    parser.LogSetupPayload(setupPayload);

    return dbus::ResultCode::SUCCESS;
}