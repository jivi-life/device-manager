#pragma once

#include "util/log.h"
#include "matter/common/MatterCommand.h"
#include <controller/DevicePairingDelegate.h>
#include <credentials/attestation_verifier/DeviceAttestationDelegate.h>
#include <controller/CHIPDeviceController.h>
#include <lib/core/CHIPError.h>
#include <lib/core/NodeId.h>

class MatterPairing : public MatterCommand
                    , public chip::Controller::DevicePairingDelegate
                    , public chip::Credentials::DeviceAttestationDelegate {
public:
    MatterPairing();
    ~MatterPairing() override = default;

    CHIP_ERROR StartPairing(chip::NodeId remoteId, const std::string& inSetupPayload);

    // MatterCommand 인터페이스 구현
    CHIP_ERROR RunMatterCommand() override;
    chip::System::Clock::Timeout GetWaitDuration() const override { return chip::System::Clock::Seconds16(120); } // 2min

    // DevicePairingDelegate 인터페이스 구현
    void OnStatusUpdate(Status status) override;
    void OnPairingComplete(CHIP_ERROR error) override;
    void OnPairingDeleted(CHIP_ERROR error) override;
    void OnReadCommissioningInfo(const chip::Controller::ReadCommissioningInfo & info) override;
    void OnCommissioningComplete(chip::NodeId deviceId, CHIP_ERROR error) override;
    void OnCommissioningSuccess(chip::PeerId peerId) override;
    void OnCommissioningFailure(chip::PeerId peerId, 
                               CHIP_ERROR error,
                               chip::Controller::CommissioningStage stageFailed,
                               chip::Optional<chip::Credentials::AttestationVerificationResult> additionalErrorInfo) override;
    void OnCommissioningStatusUpdate(chip::PeerId peerId,
                                    chip::Controller::CommissioningStage stageCompleted,
                                    CHIP_ERROR error) override;
    void OnICDRegistrationComplete(chip::ScopedNodeId deviceId, uint32_t icdCounter) override;
    void OnICDStayActiveComplete(chip::ScopedNodeId deviceId, uint32_t promisedActiveDuration) override;

    // DeviceAttestationDelegate 인터페이스 구현
    chip::Optional<uint16_t> FailSafeExpiryTimeoutSecs() const override;
    void OnDeviceAttestationCompleted(chip::Controller::DeviceCommissioner* deviceCommissioner,
                                    chip::DeviceProxy* device,
                                    const chip::Credentials::DeviceAttestationVerifier::AttestationDeviceInfo& info,
                                    chip::Credentials::AttestationVerificationResult attestationResult) override;
    bool ShouldWaitAfterDeviceAttestation() override;

private:
    chip::Controller::CommissioningParameters GetCommissioningParameters();

    chip::Controller::CommissioningParameters _commissioningParameters;
    chip::NodeId _deviceNodeId;
    std::string _inSetupPayload;

    bool _deviceIsICD = false;
};