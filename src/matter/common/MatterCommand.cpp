#include "MatterCommand.h"

// 정적 멤버 초기화
chip::Crypto::RawKeySessionKeystore MatterCommand::s_sessionKeystore;
chip::Credentials::GroupDataProviderImpl MatterCommand::s_groupDataProvider;
const chip::Credentials::AttestationTrustStore * MatterCommand::s_trustStore = nullptr;
std::map<chip::FabricId, std::unique_ptr<chip::Controller::DeviceCommissioner>> MatterCommand::s_commissioners;
// All fabrics share the same ICD client storage.
chip::app::DefaultICDClientStorage MatterCommand::s_ICDClientStorage;
chip::app::DefaultCheckInDelegate MatterCommand::s_checkInDelegate;
chip::app::CheckInHandler MatterCommand::s_checkInHandler;

CHIP_ERROR MatterCommand::Initialize() {
    TEST("MatterCommand Init");

    ReturnLogErrorOnFailure(chip::Platform::MemoryInit());
    
    ReturnLogErrorOnFailure(chip::DeviceLayer::Internal::BLEMgrImpl().ConfigureBle(0, true));
    TEST("MatterCommand Init 1");
    ReturnLogErrorOnFailure(_persistentStorage.Init());
    ReturnLogErrorOnFailure(_operationalKeystore.Init(&_persistentStorage));
    ReturnLogErrorOnFailure(_opCertStore.Init(&_persistentStorage));
    ReturnLogErrorOnFailure(s_ICDClientStorage.Init(&_persistentStorage, &s_sessionKeystore));

    TEST("MatterCommand Init 2");
    chip::Controller::FactoryInitParams factoryInitParams;

    factoryInitParams.fabricIndependentStorage = &_persistentStorage;
    factoryInitParams.operationalKeystore      = &_operationalKeystore;
    factoryInitParams.opCertStore              = &_opCertStore;
    // factoryInitParams.enableServerInteractions = false;
    factoryInitParams.sessionKeystore          = &s_sessionKeystore;

    // 패브릭의 모든 그룹 키와 IPK에 사용될 그룹 데이터 제공자를 초기화합니다.
    // 패브릭 테이블과 DeviceControllerFactory가 동일한 기본 데이터를 "공유"하므로 한 번만 수행해도 됩니다.
    // 다른 커미셔너 구현에서는 factoryInitParams를 통해 주입할 GroupDataProvider의 대체 구현을 사용할 수 있습니다.
    s_groupDataProvider.SetStorageDelegate(&_persistentStorage);
    s_groupDataProvider.SetSessionKeystore(factoryInitParams.sessionKeystore);
    ReturnLogErrorOnFailure(s_groupDataProvider.Init());
    chip::Credentials::SetGroupDataProvider(&s_groupDataProvider);
    factoryInitParams.groupDataProvider = &s_groupDataProvider;

    TEST("MatterCommand Init 3");
    uint16_t port = _persistentStorage.GetListenPort();
    factoryInitParams.listenPort = port + s_localFabricId;
    ReturnLogErrorOnFailure(chip::Controller::DeviceControllerFactory::GetInstance().Init(factoryInitParams));
    
    auto systemState = chip::Controller::DeviceControllerFactory::GetInstance().GetSystemState();
    VerifyOrReturnError(nullptr != systemState, CHIP_ERROR_INCORRECT_STATE);

    TEST("MatterCommand Init 4");
    auto server = systemState->BDXTransferServer();
    VerifyOrReturnError(nullptr != server, CHIP_ERROR_INCORRECT_STATE);

    server->SetDelegate(&MatterBDXTransferServer::GetInstance());

    TEST("MatterCommand Init 5");
    // TODO [인증서] : Matter PAA Certificate 폴더 구성하고 여기서 설정 해줘야 함.
    // https://github.com/zigbee-alliance/distributed-compliance-ledger 에서 구할 수 있는 듯 함.
    // ReturnErrorOnFailure(GetAttestationTrustStore(_paaTrustStorePath.ValueOr(nullptr), &s_trustStore));
    // TODO [인증서] : 일단은 테스트 용도로 아래 코드 사용.
    s_trustStore = chip::Credentials::GetTestAttestationTrustStore();
    
    // TODO [인증서] : 폐기된 인증서 확인 델리게이트. 필요하면 나중에 구현.
    // ReturnLogErrorOnFailure(GetAttestationRevocationDelegate(_dacRevocationSetPath.ValueOr(nullptr), &s_revocationDelegate));

    TEST("MatterCommand Init 6");
    auto engine = chip::app::InteractionModelEngine::GetInstance();
    VerifyOrReturnError(engine != nullptr, CHIP_ERROR_INCORRECT_STATE);
    ReturnLogErrorOnFailure(s_checkInDelegate.Init(&s_ICDClientStorage, engine));
    ReturnLogErrorOnFailure(s_checkInHandler.Init(chip::Controller::DeviceControllerFactory::GetInstance().GetSystemState()->ExchangeMgr(),
                                                 &s_ICDClientStorage, &s_checkInDelegate, engine));

    TEST("MatterCommand Init 7");
    ReturnLogErrorOnFailure(InitializeCommissioner(chip::kUndefinedFabricId));

    // TODO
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

    // 이벤트 루프 실행
    ReturnLogErrorOnFailure(chip::Controller::DeviceControllerFactory::GetInstance().ServiceEvents());
    
    return CHIP_NO_ERROR;
}


CHIP_ERROR MatterCommand::Execute()
{
    // TODO : 초기화를 매번 실행할 것인가? 최초 구동 시 한번만 실행되도록 구현해야 함.
    // ReturnErrorOnFailure(Initialize());

    // Matter 작업 수행 대기 호출
    CHIP_ERROR err = StartWaiting(GetWaitDuration());

    // Timeout 설정 5분
    bool timedOut;
    CHIP_ERROR cleanupErr = RunOnMatterQueue(RunCommandCleanup, chip::System::Clock::Seconds16(300), &timedOut);
    VerifyOrReturnError(cleanupErr == CHIP_NO_ERROR, cleanupErr);
    VerifyOrReturnError(!timedOut, CHIP_ERROR_TIMEOUT);
    return err;
}

void MatterCommand::RunQueuedCommand(intptr_t commandArg)
{
    auto * command = reinterpret_cast<MatterCommand *>(commandArg);

    CHIP_ERROR err = command->RunMatterCommand();
    if (err != CHIP_NO_ERROR)
    {
        command->SetCommandExitStatus(err);
    }
}

void MatterCommand::RunCommandCleanup(intptr_t commandArg)
{
    auto * command = reinterpret_cast<MatterCommand *>(commandArg);
    command->StopWaiting();
    // 필요하면 여기에 정리해야할 메소드 호출을 추가하고 메소드를 구현하면 됨. chip-tool 의 CleanupAfterRun 함수 참고.
}

CHIP_ERROR MatterCommand::RunOnMatterQueue(MatterWorkCallback callback, chip::System::Clock::Timeout timeout, bool * timedOut)
{
    {
        std::lock_guard<std::mutex> lock(_cvWaitingForResponseMutex);
        _mWaitingForResponse = true;
    }

    // Matter 스택의 작업 큐에 작업 스케줄링
    CHIP_ERROR err = chip::DeviceLayer::PlatformMgr().ScheduleWork(callback, reinterpret_cast<intptr_t>(this));
    if (err != CHIP_NO_ERROR)
    {
        {
            std::lock_guard<std::mutex> lock(_cvWaitingForResponseMutex);
            _mWaitingForResponse = false;
        }
        return err;
    }

    // 타임아웃까지 대기
    auto waitUntil = std::chrono::system_clock::now() + 
                    std::chrono::duration_cast<std::chrono::seconds>(timeout);
    
    {
        std::unique_lock<std::mutex> lock(_cvWaitingForResponseMutex);
        *timedOut = !_cvWaitingForResponse.wait_until(lock, waitUntil, 
            [this]() { return !this->_mWaitingForResponse; });
    }

    return CHIP_NO_ERROR;
}

CHIP_ERROR MatterCommand::StartWaiting(chip::System::Clock::Timeout duration)
{
    if (duration.count() == 0)
    {
        _commandExitStatus = RunMatterCommand();
    }
    else
    {
        bool timedOut;
        CHIP_ERROR err = RunOnMatterQueue(RunQueuedCommand, duration, &timedOut);
        if (CHIP_NO_ERROR != err)
        {
            return err;
        }
        if (timedOut)
        {
            _commandExitStatus = CHIP_ERROR_TIMEOUT;
        }
    }

    return _commandExitStatus;
}

void MatterCommand::StopWaiting()
{
    {
        std::lock_guard<std::mutex> lock(_cvWaitingForResponseMutex);
        _mWaitingForResponse = false;
    }
    _cvWaitingForResponse.notify_all();
}

CHIP_ERROR MatterCommand::InitializeCommissioner(chip::FabricId fabricId) {
    std::unique_ptr<chip::Controller::DeviceCommissioner> commissioner = std::make_unique<chip::Controller::DeviceCommissioner>();
    chip::Controller::SetupParams commissionerParams;

    // 기본적인 Device Attestation 설정
    commissionerParams.deviceAttestationVerifier = chip::Credentials::GetDefaultDACVerifier(s_trustStore);

    // TODO : 
    _exampleOperationalCredentialsIssuer.Initialize(_persistentStorage);

    // Commissioner 기본 설정
    commissionerParams.controllerVendorId = s_vendorId;
    commissionerParams.operationalCredentialsDelegate = &_exampleOperationalCredentialsIssuer;
    // commissionerParams.operationalKeypair = chip::Credentials::GetTestOperationalKeystore();
    // commissionerParams.controllerRCAC = chip::ByteSpan();
    // commissionerParams.controllerICAC = chip::ByteSpan();
    // commissionerParams.controllerNOC = chip::ByteSpan();

    // 다중 Commissioner 허용
    // commissionerParams.permitMultiControllerFabrics = true;

    ReturnLogErrorOnFailure(chip::Controller::DeviceControllerFactory::GetInstance().SetupCommissioner(commissionerParams, *(commissioner.get())));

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

chip::Controller::DeviceCommissioner* MatterCommand::GetCommissioner(chip::FabricId fabricId) {
    if (s_commissioners.find(fabricId) == s_commissioners.end()) {
        if(InitializeCommissioner(fabricId) != CHIP_NO_ERROR) {
            return nullptr;
        }
    }
    return s_commissioners[fabricId].get();
}

chip::Controller::DeviceCommissioner* MatterCommand::GetCurrentCommissioner() {
    return GetCommissioner(s_localFabricId);
}

void MatterCommand::Shutdown() {
    TEST("MatterCommand Shutdown");
    for (auto& commissioner : s_commissioners) {
        commissioner.second->Shutdown();
    }
    s_commissioners.clear();
}