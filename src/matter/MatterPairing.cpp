#include "matter/MatterPairing.h"

MatterPairing::MatterPairing(PairingMode pairingMode) : _pairingMode(pairingMode) {}

CHIP_ERROR MatterPairing::RunMatterCommand()
{
    auto commissioner = GetCurrentCommissioner();
    if(commissioner == nullptr) {
        ERROR("Commissioner not found");
        return CHIP_ERROR_NOT_FOUND;
    }

    commissioner->RegisterPairingDelegate(this);
    _deviceIsICD = false;

    chip::Controller::CommissioningParameters commissioningParams = GetCommissioningParameters();
    auto discoveryType = chip::Controller::DiscoveryType::kAll;
    // discoveryType = chip::Controller::DiscoveryType::kDiscoveryNetworkOnly;
    // discoveryType = chip::Controller::DiscoveryType::kDiscoveryNetworkOnlyWithoutPASEAutoRetry;

    // ReturnErrorOnFailure(MaybeDisplayTermsAndConditions(commissioningParams));
    TEST("StartPairing remoteId: %d, setupPayload: %s", _deviceNodeId, _inSetupPayload.c_str());
    return commissioner->PairDevice(_deviceNodeId, _inSetupPayload.c_str(), commissioningParams, discoveryType);
}

CHIP_ERROR MatterPairing::StartPairing(chip::NodeId remoteId, const std::string& inSetupPayload)
{
    _deviceNodeId = remoteId;
    _inSetupPayload = inSetupPayload;
    TEST("StartPairing Execute remoteId: %d, setupPayload: %s", _deviceNodeId, _inSetupPayload.c_str());
    return Execute();
}

chip::Controller::CommissioningParameters MatterPairing::GetCommissioningParameters()
{
    chip::Controller::CommissioningParameters params = chip::Controller::CommissioningParameters();
    params.SetSkipCommissioningComplete(false);
    
    // FOR TEST : 현재 테스트 환경 bypass attestation verification 인 경우만 아래 코드 적용함. bypass 아닐때는 제외하도록 수정 필요.
    params.SetDeviceAttestationDelegate(this);
    
    // FOR TEST : Wifi 네트워크 정보 설정
    const char* ssid = "FASTFIVE_3F-C";
    const char* password = "five0401";
    // const char* ssid = "kmin";
    // const char* password = "rkdgusals";
    params.SetWiFiCredentials(chip::Controller::WiFiCredentials(chip::ByteSpan(reinterpret_cast<const uint8_t*>(ssid), strlen(ssid)), 
                                                               chip::ByteSpan(reinterpret_cast<const uint8_t*>(password), strlen(password))));
    
    // TODO : Thread 네트워크 구현 필요
    // params.SetThreadOperationalDataset(mOperationalDataset);
    
    // 국가 코드 설정
    params.SetCountryCode(chip::CharSpan::fromCharString("KR"));


    // mTCAcknowledgements and mTCAcknowledgementVersion are optional, but related. When one is missing, default the value to 0, to
    // increase the test tools ability to test the applications.
    // if (mTCAcknowledgements.HasValue() || mTCAcknowledgementVersion.HasValue())
    // {
    //     TermsAndConditionsAcknowledgement termsAndConditionsAcknowledgement = {
    //         .acceptedTermsAndConditions        = mTCAcknowledgements.ValueOr(0),
    //         .acceptedTermsAndConditionsVersion = mTCAcknowledgementVersion.ValueOr(0),
    //     };
    //     params.SetTermsAndConditionsAcknowledgement(termsAndConditionsAcknowledgement);
    // }

    // mTimeZoneList is an optional argument managed by TypedComplexArgument mComplex_TimeZones.
    // Since optional Complex arguments are not currently supported via the <chip::Optional> class,
    // we will use mTimeZoneList.data() value to determine if the argument was provided.
    // if (mTimeZoneList.data())
    // {
    //     params.SetTimeZone(mTimeZoneList);
    // }

    // miDSTOffsetList is an optional argument managed by TypedComplexArgument mComplex_DSTOffsets.
    // Since optional Complex arguments are not currently supported via the <chip::Optional> class,
    // we will use mTimeZoneList.data() value to determine if the argument was provided.
    // if (mDSTOffsetList.data())
    // {
    //     params.SetDSTOffsets(mDSTOffsetList);
    // }

    // if (mICDRegistration.ValueOr(false))
    // {
    //     params.SetICDRegistrationStrategy(ICDRegistrationStrategy::kBeforeComplete);

    //     if (!mICDSymmetricKey.HasValue())
    //     {
    //         Crypto::DRBG_get_bytes(mRandomGeneratedICDSymmetricKey, sizeof(mRandomGeneratedICDSymmetricKey));
    //         mICDSymmetricKey.SetValue(ByteSpan(mRandomGeneratedICDSymmetricKey));
    //     }
    //     if (!mICDCheckInNodeId.HasValue())
    //     {
    //         mICDCheckInNodeId.SetValue(CurrentCommissioner().GetNodeId());
    //     }
    //     if (!mICDMonitoredSubject.HasValue())
    //     {
    //         mICDMonitoredSubject.SetValue(mICDCheckInNodeId.Value());
    //     }
    //     if (!mICDClientType.HasValue())
    //     {
    //         mICDClientType.SetValue(app::Clusters::IcdManagement::ClientTypeEnum::kPermanent);
    //     }
    //     // These Optionals must have values now.
    //     // The commissioner will verify these values.
    //     params.SetICDSymmetricKey(mICDSymmetricKey.Value());
    //     if (mICDStayActiveDurationMsec.HasValue())
    //     {
    //         params.SetICDStayActiveDurationMsec(mICDStayActiveDurationMsec.Value());
    //     }
    //     params.SetICDCheckInNodeId(mICDCheckInNodeId.Value());
    //     params.SetICDMonitoredSubject(mICDMonitoredSubject.Value());
    //     params.SetICDClientType(mICDClientType.Value());
    // }

    return params;
}

void MatterPairing::OnStatusUpdate(Status status) {
    switch (status) {
        case Status::SecurePairingSuccess:
            LOG("Secure Pairing Success");
            break;
        case Status::SecurePairingFailed:
            ERROR("Secure Pairing Failed");
            SetCommandExitStatus(CHIP_ERROR_INCORRECT_STATE);
            break;
    }
}

void MatterPairing::OnPairingComplete(CHIP_ERROR error) {
    if (error == CHIP_NO_ERROR) {
        LOG("Pairing Complete Success");
    } else {
        ERROR("Pairing Complete Failed: %s", chip::ErrorStr(error));
        SetCommandExitStatus(error);
    }
}

void MatterPairing::OnPairingDeleted(CHIP_ERROR error) {
    if (error == CHIP_NO_ERROR) {
        LOG("Pairing Deleted Success");
    } else {
        ERROR("Pairing Deleted Failed: %s", chip::ErrorStr(error));
    }
    SetCommandExitStatus(error);
}


void MatterPairing::OnCommissioningComplete(chip::NodeId deviceId, CHIP_ERROR error) {
    if (error == CHIP_NO_ERROR) {
        LOG("Commissioning Complete Success for Device ID: %" PRIu64, deviceId);
    } else {
        // When ICD device commissioning fails, the ICDClientInfo stored in OnICDRegistrationComplete needs to be removed.
        if (_deviceIsICD)
        {
            CHIP_ERROR deleteEntryError = MatterCommand::s_ICDClientStorage.DeleteEntry(chip::ScopedNodeId(_deviceNodeId, GetCurrentCommissioner()->GetFabricIndex()));
            if (deleteEntryError != CHIP_NO_ERROR)
            {
                ERROR("Failed to delete ICD entry: %s", chip::ErrorStr(deleteEntryError));
            }
        }
        ERROR("Commissioning Complete Failed for Device ID: %" PRIu64 ", error: %s", deviceId, chip::ErrorStr(error));
    }
}

void MatterPairing::OnReadCommissioningInfo(const chip::Controller::ReadCommissioningInfo & info) {
    LOG("OnReadCommissioningInfo - vendorId=0x%04X productId=0x%04X", info.basic.vendorId, info.basic.productId);

    // The string in CharSpan received from the device is not null-terminated, we use std::string here for coping and
    // appending a numm-terminator at the end of the string.
    std::string userActiveModeTriggerInstruction;

    // Note: the callback doesn't own the buffer, should make a copy if it will be used it later.
    if (info.icd.userActiveModeTriggerInstruction.size() != 0)
    {
        userActiveModeTriggerInstruction = std::string(info.icd.userActiveModeTriggerInstruction.data(), info.icd.userActiveModeTriggerInstruction.size());
    }

    if (info.icd.userActiveModeTriggerHint.HasAny())
    {
        LOG("OnReadCommissioningInfo - LIT UserActiveModeTriggerHint=0x%08x", info.icd.userActiveModeTriggerHint.Raw());
        LOG("OnReadCommissioningInfo - LIT UserActiveModeTriggerInstruction=%s", userActiveModeTriggerInstruction.c_str());
    }
    LOG("OnReadCommissioningInfo ICD - IdleModeDuration=%u activeModeDuration=%u activeModeThreshold=%u",
        info.icd.idleModeDuration, info.icd.activeModeDuration, info.icd.activeModeThreshold);
}

void MatterPairing::OnICDRegistrationComplete(chip::ScopedNodeId deviceId, uint32_t icdCounter)
{
    LOG("OnICDRegistrationComplete - deviceId: %" PRIu64, deviceId.GetNodeId());
}

void MatterPairing::OnICDStayActiveComplete(chip::ScopedNodeId deviceId, uint32_t promisedActiveDuration)
{
    LOG("OnICDStayActiveComplete - deviceId: %" PRIu64, deviceId.GetNodeId());
}

void MatterPairing::OnCommissioningSuccess(chip::PeerId peerId) {
    LOG("Commissioning Success for Peer ID: %" PRIu64, peerId.GetNodeId());
}

void MatterPairing::OnCommissioningFailure(chip::PeerId peerId, 
                                         CHIP_ERROR error,
                                         chip::Controller::CommissioningStage stageFailed,
                                         chip::Optional<chip::Credentials::AttestationVerificationResult> additionalErrorInfo) {
    ERROR("Commissioning Failed for Peer ID: %" PRIu64 ", Stage: %d, Error: %s",
          peerId.GetNodeId(), static_cast<int>(stageFailed), chip::ErrorStr(error));
    
    if (additionalErrorInfo.HasValue()) {
        ERROR("Additional Error Info: %d", static_cast<int>(additionalErrorInfo.Value()));
    }
}

void MatterPairing::OnCommissioningStatusUpdate(chip::PeerId peerId,
                                              chip::Controller::CommissioningStage stageCompleted,
                                              CHIP_ERROR error) {
    if (error == CHIP_NO_ERROR) {
        LOG("Commissioning Stage %d Completed for Peer ID: %" PRIu64,
            static_cast<int>(stageCompleted), peerId.GetNodeId());
    } else {
        ERROR("Commissioning Stage %d Failed for Peer ID: %" PRIu64 ", Error: %s",
              static_cast<int>(stageCompleted), peerId.GetNodeId(), chip::ErrorStr(error));
    }
}

chip::Optional<uint16_t> MatterPairing::FailSafeExpiryTimeoutSecs() const
{
    TEST("FailSafeExpiryTimeoutSecs");
    // No timeout
    return chip::Optional<uint16_t>();
}

void MatterPairing::OnDeviceAttestationCompleted(
    chip::Controller::DeviceCommissioner* deviceCommissioner,
    chip::DeviceProxy* device,
    const chip::Credentials::DeviceAttestationVerifier::AttestationDeviceInfo& info,
    chip::Credentials::AttestationVerificationResult attestationResult)
{
    // FOR TEST : Bypass attestation verification, continue with success
    auto err = deviceCommissioner->ContinueCommissioningAfterDeviceAttestation(device, chip::Credentials::AttestationVerificationResult::kSuccess);
    if (CHIP_NO_ERROR != err)
    {
        ERROR("ContinueCommissioningAfterDeviceAttestation failed: %s", chip::ErrorStr(err));
        SetCommandExitStatus(err);
    }else{
        TEST("ContinueCommissioningAfterDeviceAttestation success");
    }

    // if (attestationResult == chip::Credentials::AttestationVerificationResult::kSuccess)
    // {
    //     LOG("Device attestation completed successfully");
    //     // 인증 성공 시 추가 검증 로직이 필요한 경우 여기에 구현
    // }
    // else
    // {
    //     ERROR("Device attestation failed with result: %d", static_cast<int>(attestationResult));
    //     // 인증 실패 시 처리 로직이 필요한 경우 여기에 구현
    // }
}

bool MatterPairing::ShouldWaitAfterDeviceAttestation()
{
    // 기본적으로 인증 후 대기하지 않음
    TEST("ShouldWaitAfterDeviceAttestation");
    return false;
}

void MatterPairing::OnDiscoveredDevice(const chip::Dnssd::CommissionNodeData & nodeData) 
{
    TEST("OnDiscoveredDevice");
    // Ignore nodes with closed commissioning window
    VerifyOrReturn(nodeData.commissioningMode != 0);

    auto & resolutionData = nodeData;

    const uint16_t port = resolutionData.port;
    char buf[chip::Inet::IPAddress::kMaxStringLength];
    resolutionData.ipAddress[0].ToString(buf);
    LOG("Discovered Device: %s:%u", buf, port);

    // Stop Mdns discovery.
    auto err = GetCurrentCommissioner()->StopCommissionableDiscovery();

    // Some platforms does not implement a mechanism to stop mdns browse, so
    // we just ignore CHIP_ERROR_NOT_IMPLEMENTED instead of bailing out.
    if (CHIP_NO_ERROR != err && CHIP_ERROR_NOT_IMPLEMENTED != err)
    {
        SetCommandExitStatus(err);
        return;
    }

    GetCurrentCommissioner()->RegisterDeviceDiscoveryDelegate(nullptr);

    auto interfaceId = resolutionData.ipAddress[0].IsIPv6LinkLocal() ? resolutionData.interfaceId : chip::Inet::InterfaceId::Null();
    auto peerAddress = chip::Transport::PeerAddress::UDP(resolutionData.ipAddress[0], port, interfaceId);
    // err              = Pair(_deviceNodeId, peerAddress);
    if (CHIP_NO_ERROR != err)
    {
        SetCommandExitStatus(err);
    }
}