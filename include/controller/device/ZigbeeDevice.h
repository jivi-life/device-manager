#ifndef ZIGBEE_DEVICE_H
#define ZIGBEE_DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include "controller/device/zigbee.h"
#include "util/json.h"
#include "util/log.h"

class ZigbeeDevice {
public:
    ZigbeeDevice(
        zigbee::device::Type type
        , std::string friendlyName
        , std::string ieeeAddr
        , uint16_t networkAddress
        , bool isSupported
        , bool disabled
        , json definition
        , json endpoints
        , bool interviewCompleted
        , bool interviewing
        , std::optional<std::string> dateCode = std::nullopt
        , std::optional<std::string> modelId = std::nullopt
        , std::optional<std::string> manufacturerName = std::nullopt
        , std::optional<std::string> powerSource = std::nullopt
    );
    ~ZigbeeDevice();

    // FOT TEST
    std::string toString();

    // setter
    void setNetworkAddress(uint16_t networkAddress);
    void setDisabled(bool disabled);
    void setInterviewCompleted(bool interviewCompleted);
    void setInterviewing(bool interviewing);

    // getter
    std::string getFriendlyName();
    zigbee::device::Type getType();
    
private:
    zigbee::device::Type _type; // 장치 유형
    std::string _friendlyName; // 장치 이름
    std::string _ieeeAddr; // 장치 IEEE 주소
    uint16_t _networkAddress; // 장치 네트워크 주소
    bool _isSupported; // 
    bool _disabled; // 
    json _definition; // TODO : data parsing
    json _endpoints; // TODO : data parsing
    std::optional<std::string> _powerSource; // 장치 전원 소스
    std::optional<std::string> _modelId; // 장치 모델 ID
    std::optional<std::string> _manufacturerName; // 장치 제조사 이름
    bool _interviewCompleted; // 장치 인터뷰 완료 여부
    bool _interviewing; // 장치 인터뷰 진행중 여부
    std::optional<std::string> _dateCode; // 장치 날짜 코드
    uint32_t _lastSeen = 0; // 장치 마지막 업데이트 시간
    uint8_t _linkQuality = 0; // 장치 링크 품질

    // TODO [검토] : 없어도 되나?
    std::optional<std::string> _swBuildId; // 장치 소프트웨어 빌드 ID
    std::optional<uint16_t> _manufacturerID; // 장치 제조사 ID
    std::optional<uint32_t> _appVersion; // 장치 애플리케이션 버전
    std::optional<uint32_t> _stackVersion; // 장치 스택 버전
    std::optional<uint32_t> _zclVersion; // 장치 ZCL 버전
    std::optional<uint32_t> _hwVersion; // 장치 하드웨어 버전
    std::map<std::string, std::string> _meta; // 장치 메타 데이터
    int _checkinInterval = -1; // 장치 체크인 간격
    uint32_t _pendingRequestTimeout = 0; // 장치 대기 요청 제한 시간
};

#endif // ZIGBEE_DEVICE_H