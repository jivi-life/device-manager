#ifndef DEVICE_H
#define DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include "controller/types.h"
#include "util/utils.h"
#include "adapter/ZigbeeAdapter.h"
#include "controller/device/EndPoint.h"
class Device {
public:
    Device(device::DeviceType type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted);
    ~Device();

    // setter
    void setAdapter(ZigbeeAdapter* adapter);
    void setType(const device::DeviceType& type);
    void setNetworkAddress(const uint16_t& networkAddress);
    void setID(const uint32_t& id);
    void setManufacturerName(const std::string& manufacturerName);
    void setPowerSource(const std::string& powerSource);
    void setModelID(const std::string& modelID);
    void setApplicationVersion(const uint32_t& applicationVersion);
    void setEndpoints(const std::vector<EndPoint>& endpoints);
    void setStackVersion(const uint32_t& stackVersion);
    void setZclVersion(const uint32_t& zclVersion);
    void setHardwareVersion(const uint32_t& hardwareVersion);
    void setDateCode(const std::string& dateCode);
    void setSoftwareBuildID(const std::string& softwareBuildID);
    void setInterviewCompleted(const bool& interviewCompleted);
    void setMeta(const std::map<std::string, std::string>& meta);
    void updateLastSeen();
    void setCheckinInterval(const uint32_t& checkinInterval);
    void setPendingRequestTimeout(const uint32_t& pendingRequestTimeout);
    // getter
    uint32_t getID() const;
    device::DeviceType getType() const;
    uint64_t getIEEEAddress() const;
    uint16_t getNetworkAddress() const;
    uint16_t getManufacturerID() const;
    std::string getManufacturerName() const;
    std::string getPowerSource() const;
    std::string getModelID() const;
    uint32_t getApplicationVersion() const;
    std::vector<EndPoint> getEndpoints() const;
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

private:
    ZigbeeAdapter* adapter;
    // 내부 관리용 ID
    uint32_t ID = 0;
    // 장치 유형
    device::DeviceType type;
    // 장치 IEEE 주소
    uint64_t ieeeAddr;
    // 장치 네트워크 주소
    uint16_t networkAddress;
    // 장치 제조사 ID
    uint16_t manufacturerID = 0xFFFF;
    // 장치 엔드포인트
    std::vector<EndPoint> endpoints;
    // 장치 제조사 이름
    std::string manufacturerName = "";
    // 장치 전원 소스
    std::string powerSource = "";
    // 장치 모델 ID
    std::string modelID = "";
    // 장치 애플리케이션 버전
    uint32_t applicationVersion = 0;
    // 장치 스택 버전
    uint32_t stackVersion = 0;
    // 장치 ZCL 버전
    uint32_t zclVersion = 0;
    // 장치 하드웨어 버전
    uint32_t hardwareVersion = 0;
    // 장치 날짜 코드
    std::string dateCode = "";
    // 장치 소프트웨어 빌드 ID
    std::string softwareBuildID = "";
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

    bool interviewing = false;

    void interviewInternal();
    // 장치 노드 디스크립터 요청.
    void requestNodeDescriptor();
    // 장치 활성 엔드포인트 요청.
    void requestActiveEndpoints();

    bool hasEndpoint(uint8_t endpointID);
};
#endif // DEVICE_H
