#pragma once

#include <functional>
#include <string>
#include <map>
#include <cstdint>
#include <nlohmann/json.hpp>
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/model/devicemanager/Device.h"

// DeviceEndpoint는 "실제 제어점"(예: 멀티 게이트 스위치의 left/right) 하나를 나타낸다.
// 사용자 지정 이름/위치를 갖고, 자신에게 속한 expose/state만 노출한다.
// 쓰기(set) 경로는 ZigbeeDevice::SetState로 일원화되었으므로 여기서는 다루지 않는다.
class DeviceEndpoint {
public:
    using GetStateCallback = std::function<nlohmann::json()>;

    DeviceEndpoint(const std::string& endpointId,
                   const std::string& deviceId,
                   std::map<std::string, jivi::model::Expose> exposes,
                   GetStateCallback getState);
    ~DeviceEndpoint() = default;

    std::string GetEndpointId() const { return _endpointId; }
    const std::map<std::string, jivi::model::Expose>& GetExposes() const { return _exposes; }

    // MQTT에서 수신한 상태 업데이트 중 자신의 property만 필터하여 SSE 발행.
    void UpdateState(const nlohmann::json& receivedState);

    core::ResultCode SetEndpointName(const std::string& endpointName);
    core::ResultCode GetEndpointName(std::string& endpointName) const;

    core::ResultCode SetEndpointLocation(uint64_t locationId);
    uint64_t GetEndpointLocation() const { return _locationId; }

    // 전체 jivi::model::Endpoint 구조 반환 (ZigbeeDevice::GetJiviModelDevice 에서 사용)
    jivi::model::Endpoint BuildEndpoint() const;

private:
    void EmitStateNotify(const nlohmann::json& state);

    std::string _endpointId;
    std::string _deviceId;
    std::string _endpointName;
    uint64_t    _locationId = 0;

    std::map<std::string, jivi::model::Expose> _exposes;
    GetStateCallback _getState;
};
