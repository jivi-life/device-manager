#pragma once

#include <cstdint>
#include <string>
#include <vector>

// device의 base 정적 스냅샷(언어 무관) 전송용 경량 DTO.
// ObjectBox 엔티티(Device/DeviceExpose/Endpoint)와 in-memory ZigbeeDevice 사이를 오간다.
// objectbox 헤더에 의존하지 않으므로 device 레이어에서 가볍게 include 가능.
namespace devicedb {

// expose 1건. device 전역 expose는 endpointId == "" (model::Expose.endpoint 규약과 동일).
struct ExposeRow {
    std::string endpointId;     // "" = device 전역
    std::string property;
    std::string exposeType;     // numeric/binary/enum/composite/list/text
    std::string label;          // z2m 영문 label (fallback)
    std::string description;    // z2m 영문 description (fallback)
    std::string role;           // primary/config/diagnostic
    int32_t     access = 0;
    std::string attributesJson; // nlohmann::json::dump()
};

struct DeviceSnapshot {
    std::string deviceId;
    std::string protocolType;
    std::string type;           // Coordinator/Router/EndDevice/GreenPower/Unknown
    std::string model;
    std::string vendor;
    std::string powerSource;
    std::string description;    // z2m 영문 description (fallback 기준값)
    bool        supportsOta = false;
    std::string registrationState;

    // read(복원) 시 채워진다. write(upsert) 시에는 base 보존을 위해 사용하지 않는다.
    std::string deviceName;
    uint64_t    locationId = 0;

    std::vector<ExposeRow>   exposes;
    std::vector<std::string> endpointIds;  // 실제 named endpoint id 목록
};

} // namespace devicedb
