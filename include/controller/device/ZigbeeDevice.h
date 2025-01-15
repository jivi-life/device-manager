#ifndef ZIGBEE_DEVICE_H
#define ZIGBEE_DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include "controller/device/zigbee.h"

class ZigbeeDevice {
public:
    ZigbeeDevice(zigbee::device::Type type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted);
    ~ZigbeeDevice();

    // setter
    
private:
    // 장치 유형
    zigbee::device::Type type;
    // 장치 IEEE 주소
    uint64_t ieeeAddr;
    // 장치 네트워크 주소
    uint16_t networkAddress;
    // 장치 제조사 ID
    std::optional<uint16_t> manufacturerID;
    // 장치 엔드포인트
    std::vector<uint16_t> endpoints;
    // 장치 제조사 이름
    std::optional<std::string> manufacturerName;
    // 장치 전원 소스
    std::optional<std::string> powerSource;
    // 장치 모델 ID
    std::optional<std::string> modelId;
    // 장치 애플리케이션 버전
    std::optional<uint32_t> appVersion;
    // 장치 스택 버전
    std::optional<uint32_t> stackVersion;
    // 장치 ZCL 버전
    std::optional<uint32_t> zclVersion;
    // 장치 하드웨어 버전
    std::optional<uint32_t> hwVersion;
    // 장치 날짜 코드
    std::optional<std::string> dateCode;
    // 장치 소프트웨어 빌드 ID
    std::optional<std::string> swBuildId;
    // 장치 인터뷰 완료 여부
    bool interviewCompleted;
    // 장치 메타 데이터
    std::map<std::string, std::string> meta;
    // 장치 마지막 업데이트 시간
    uint32_t lastSeen = 0;
    // 장치 체크인 간격
    int checkinInterval = -1;
    // 장치 대기 요청 제한 시간
    uint32_t pendingRequestTimeout = 0;
    // 장치 링크 품질
    uint8_t linkQuality = 0;
};

#endif // ZIGBEE_DEVICE_H