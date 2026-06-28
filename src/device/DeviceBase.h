#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/model/devicemanager/Device.h"

// Device 등록(셋업) 라이프사이클 상태값. interviewing -> insighting -> ready -> done
namespace device::regstate {
    inline constexpr const char* INTERVIEWING = "interviewing"; // z2m 인터뷰 진행 중
    inline constexpr const char* INSIGHTING   = "insighting";   // 인터뷰 완료, Insight service 분석 중
    inline constexpr const char* READY        = "ready";        // 분석 1차 완료
    inline constexpr const char* DONE         = "done";         // 분석 모두 완료
}

class DeviceBase {
public:
    explicit DeviceBase(const std::string& deviceId);
    virtual ~DeviceBase() = default;

    std::string GetDeviceId()      const { return _deviceId; }
    std::string GetProtocolType()  const { return _protocolType; }

    // locale이 비어있지 않으면 해당 언어의 label/description 오버레이를 적용한다(없으면 영문 fallback).
    virtual jivi::model::Device GetJiviModelDevice(const std::string& locale) const = 0;

    virtual std::vector<std::string> GetEndpointIds() const { return {}; }

    // Endpoint 메타 편집. endpoint 개념이 없는 프로토콜은 기본 INVALID_REQUEST.
    virtual core::ResultCode SetEndpointName(const std::string& /*endpointId*/, const std::string& /*name*/)
    { return core::INVALID_REQUEST; }
    virtual core::ResultCode SetEndpointLocation(const std::string& /*endpointId*/, uint64_t /*locationId*/)
    { return core::INVALID_REQUEST; }

    core::ResultCode SetDeviceName(const std::string& deviceName);
    core::ResultCode GetDeviceName(std::string& deviceName) const;
    void EmitNameChanged(const std::string& deviceName);

    bool IsOnline() const { return _online; }
    void SetOnline(bool online);

    uint64_t GetLocationId() const { return _locationId; }
    void ResetLocation();
    core::ResultCode SetLocation(uint64_t locationId);

    std::string GetRegistrationState() const;

    // Insight 1차(번역+이름추천) 결과를 DB+라이브에 반영한다. 빈 응답이면 no-op.
    void ApplyInsightTranslation(const nlohmann::json& result);

    // Insight 2차(expose priority) 결과를 DB에 반영한다. 빈 응답이면 no-op.
    void ApplyExposePriority(const nlohmann::json& result);

    // Insight 분석 단계 완료 콜백 (백그라운드 워커 스레드에서 호출).
    void OnInsightServiceTransDone() { SetRegistrationState(device::regstate::READY); } // 번역+이름추천 완료
    void OnInsightServiceExposePrtyDone() { SetRegistrationState(device::regstate::DONE); }  // expose priority 완료

    // ===== TEST-ONLY(registration-state): 제거 예정 =====
    // 테스트용 REST API에서 registrationState를 강제 설정(DB persist + 이벤트 발행 포함).
    // 운영 코드에서는 사용하지 말 것.
    void ForceSetRegistrationStateForTest(const std::string& state) { SetRegistrationState(state); }
    // ===== /TEST-ONLY =====

protected:
    // 등록 라이프사이클 상태 변경. 값이 바뀔 때만 DeviceAdded 이벤트로 상태를 송신한다.
    void SetRegistrationState(const std::string& state);

    std::string _deviceId;
    std::string _protocolType;
    std::string _deviceName;
    uint64_t    _locationId = 0;
    bool        _online = false;

    // 등록 상태는 MQTT 콜백 스레드(insighting)와 Insight 워커 스레드(ready/done)에서
    // 쓰이고 HTTP 핸들러 스레드에서 읽히므로 mutex로 보호한다.
    mutable std::mutex _regStateMutex;
    std::string _registrationState = device::regstate::INTERVIEWING;
};
