#ifndef DEVICE_H
#define DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include "controller/types.h"
#include "util/utils.h"
#include "adapter/ZigbeeAdapter.h"
#include "controller/device/EndPoint.h"
#include "util/json.h"
class Device {
public:
    Device(controller::DeviceType type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted);
    ~Device();

    // setter
    void setAdapter(ZigbeeAdapter* adapter);
    void setNetworkAddress(const uint16_t& networkAddress);
    void setLinkQuality(const uint8_t& linkQuality);
    void updateLastSeen();

    // getter
    // TODO : 사용하지 않는 getter 제거.
    uint32_t getID() const;
    uint64_t getIEEEAddress() const;
    uint16_t getNetworkAddress() const;
    std::string getManufacturerName() const;
    std::string getPowerSource() const;
    std::string getModelID() const;
    uint32_t getApplicationVersion() const;
    uint32_t getStackVersion() const;
    uint32_t getZclVersion() const;
    uint32_t getHardwareVersion() const;
    std::string getDateCode() const;
    std::string getSoftwareBuildID() const;
    bool getInterviewCompleted() const;
    std::map<std::string, std::string> getMeta() const;
    uint32_t getLastSeen() const;
    uint32_t getCheckinInterval() const;
    uint32_t getPendingRequestTimeout() const;

    // 장치 인터뷰 진행.
    void startInterview();
    void onZclData(const MTResponse& response);

    EndPoint* getEndpoint(const uint8_t& endpointID);
    EndPoint* createEndpoint(const uint8_t& endpointID);

private:
    // TODO : 사용하지 않는 변수 제거.
    ZigbeeAdapter* adapter;
    // 내부 관리용 ID
    uint32_t ID = 0;
    // 장치 유형
    controller::DeviceType type;
    // 장치 IEEE 주소
    uint64_t ieeeAddr;
    // 장치 네트워크 주소
    uint16_t networkAddress;
    // 장치 제조사 ID
    std::optional<uint16_t> manufacturerID;
    // 장치 엔드포인트
    std::vector<std::unique_ptr<EndPoint>> endpoints;
    // 장치 제조사 이름
    std::string manufacturerName = "";
    // 장치 전원 소스
    std::string powerSource = zcl::POWER_SOURCES.at(0);
    // 장치 모델 ID
    std::string modelId = "";
    // 장치 애플리케이션 버전
    uint32_t appVersion = 0;
    // 장치 스택 버전
    uint32_t stackVersion = 0;
    // 장치 ZCL 버전
    uint32_t zclVersion = 0;
    // 장치 하드웨어 버전
    uint32_t hwVersion = 0;
    // 장치 날짜 코드
    std::string dateCode = "";
    // 장치 소프트웨어 빌드 ID
    std::string swBuildId = "";
    // 장치 인터뷰 완료 여부
    bool interviewCompleted;
    // 장치 메타 데이터
    std::map<std::string, std::string> meta;
    // 장치 마지막 업데이트 시간
    uint32_t lastSeen = 0;
    // 장치 체크인 간격
    uint32_t checkinInterval = 0;
    // 장치 대기 요청 제한 시간
    uint32_t pendingRequestTimeout = 0;
    // 장치 링크 품질
    uint8_t linkQuality = 0;

    bool interviewing = false;
    uint8_t lastDefaultResponseSequenceNumber = 0;

    void interviewInternal();
    // 장치 노드 디스크립터 요청.
    void requestNodeDescriptor();
    // 장치 활성 엔드포인트 요청.
    void requestActiveEndpoints();

    bool hasEndpoint(uint8_t endpointID);

    // EndPoint 에서 읽은 데이터를 Device 데이터에 업데이트.
    void updateDeviceData(const EndPoint& endpoint);
};
#endif // DEVICE_H
