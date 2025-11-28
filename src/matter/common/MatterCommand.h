#pragma once

#include <platform/CHIPDeviceLayer.h>
#include <controller/CHIPDeviceControllerFactory.h>
#include <credentials/attestation_verifier/DefaultDeviceAttestationVerifier.h>
#include <mutex>
#include <condition_variable>
#include <map>
#include <memory>
#include "common/util/log.h"
#include "controller/database/MatterStorage.h"
#include <crypto/PersistentStorageOperationalKeystore.h>
#include <credentials/PersistentStorageOpCertStore.h>
#include <crypto/RawKeySessionKeystore.h>
#include <credentials/GroupDataProviderImpl.h>
#include <credentials/attestation_verifier/DefaultDeviceAttestationVerifier.h>
#include <controller/CHIPDeviceControllerFactory.h>
#include <app/icd/client/DefaultICDClientStorage.h>
#include <app/icd/client/DefaultCheckInDelegate.h>
#include <app/icd/client/CheckInHandler.h>
#include "matter/MatterBDXTransferServer.h"

// TODO : example을 사용 중임. example 사용하지 않도록 수정 필요.
#include <controller/ExampleOperationalCredentialsIssuer.h>

class MatterCommand {
public:
    MatterCommand() = default;
    virtual ~MatterCommand() = default;

    CHIP_ERROR Initialize();

    // 명령어 실행 메서드
    CHIP_ERROR Execute();

    // 상태 설정하고 RunCommand 종료
    void SetCommandExitStatus(CHIP_ERROR status) { 
        _commandExitStatus = status;
        StopWaiting();
    }

    // 명령어 종료 상태 반환
    CHIP_ERROR GetCommandExitStatus() const { return _commandExitStatus; }

protected:
    // RunMatterCommand() 메서드는 CHIP 스택을 안전하게 접근할 수 있는 환경에서 호출됩니다.
    // 메서드의 규칙은 다음과 같습니다:
    // 1) 에러가 반환되면 SetCommandExitStatus를 호출하지 않아야 합니다.
    // 2) 성공이 반환되면 SetCommandExitStatus를 호출했거나 이를 호출할 비동기 작업이 예약되어 있어야 합니다.
    virtual CHIP_ERROR RunMatterCommand() = 0;
    // RunMatterCommand() 메서드의 대기 시간. 이후엔 timeout 처리
    virtual chip::System::Clock::Timeout GetWaitDuration() const = 0;

    chip::Controller::DeviceCommissioner* GetCurrentCommissioner();
    chip::Controller::DeviceCommissioner* GetCommissioner(chip::FabricId fabricId);
    
    MatterStorage _persistentStorage;
    chip::PersistentStorageOperationalKeystore _operationalKeystore;
    chip::Credentials::PersistentStorageOpCertStore _opCertStore;
    static chip::Crypto::RawKeySessionKeystore s_sessionKeystore;

    static chip::Credentials::GroupDataProviderImpl s_groupDataProvider;
    static chip::app::DefaultICDClientStorage s_ICDClientStorage; // TODO: CHIPCommand 참고하여 cpp에 구현
    static chip::app::DefaultCheckInDelegate s_checkInDelegate; // TODO: CHIPCommand 참고하여 cpp에 구현
    static chip::app::CheckInHandler s_checkInHandler; // TODO: CHIPCommand 참고하여 cpp에 구현

    static constexpr chip::NodeId s_matterControllerNodeId = 1; // 1 고정
    static constexpr chip::FabricId s_localFabricId = 44;

    void Shutdown();

private:
    CHIP_ERROR InitializeCommissioner(chip::FabricId fabricId);

    static std::map<chip::FabricId, std::unique_ptr<chip::Controller::DeviceCommissioner>> s_commissioners;
    static constexpr chip::VendorId s_vendorId = chip::VendorId::TestVendor1;

    static const chip::Credentials::AttestationTrustStore * s_trustStore;

    // TODO [인증서] : 폐기된 인증서 확인 델리게이트. 필요하면 나중에 구현.
    // static chip::Credentials::DeviceAttestationRevocationDelegate * s_revocationDelegate;

    // Matter 큐에서 실행될 정적 콜백 함수
    static void RunQueuedCommand(intptr_t commandArg);
    typedef decltype(RunQueuedCommand) MatterWorkCallback;
    static void RunCommandCleanup(intptr_t commandArg);

    // Run the given callback on the Matter thread.  Return whether we managed
    // to successfully dispatch it to the Matter thread.  If we did, *timedOut
    // will be set to whether we timed out or whether our _waitingForResponse
    // got set to false by the callback itself.
    // callback을 Matter 스레드에서 실행하도록 Queue에 디스패치 합니다.
    // 디스패치 성공 여부를 반환합니다.
    // 성공적으로 디스패치된 경우, *timedOut은 타임아웃 여부 또는 콜백 자체에 의해 _waitingForResponse가 
    // false로 설정되었는지 여부를 나타냅니다.
    CHIP_ERROR RunOnMatterQueue(MatterWorkCallback callback, chip::System::Clock::Timeout timeout, bool * timedOut);

    CHIP_ERROR _commandExitStatus = CHIP_ERROR_INTERNAL;

    CHIP_ERROR StartWaiting(chip::System::Clock::Timeout seconds);
    void StopWaiting();

    std::condition_variable _cvWaitingForResponse;
    std::mutex _cvWaitingForResponseMutex;
    bool _mWaitingForResponse{ true };

    chip::Controller::ExampleOperationalCredentialsIssuer _exampleOperationalCredentialsIssuer;

};
