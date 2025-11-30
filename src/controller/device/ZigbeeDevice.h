#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include <memory>
#include <functional>
#include "controller/device/DeviceBase.h"
#include "controller/device/zigbee_defs.h"
#include "controller/device/expose/ZigbeeExpose.h"
#include "controller/device/expose/ZigbeeExposeUtils.h"
#include "mqtt/MqttAdapter.h"
#include "dbus/DBusSignalEmitter.h"
#include "common/util/log.h"
#include <json/json.h>

// Forward declaration
class ZigbeeChildDevice;

class ZigbeeDevice : public Device {
public:
    ZigbeeDevice(const Json::Value& z2mDeviceJsonData);
    ~ZigbeeDevice();

    void update(const Json::Value& z2mDeviceJsonData);

    // setter
    void setNetworkAddress(uint16_t networkAddress);
    void setDisabled(bool disabled);
    void setInterviewCompleted(bool interviewCompleted);
    void setInterviewing(bool interviewing);
    void updateState(const std::string& stateJsonString);

    // getter
    zigbee::device::Type getType();
    Json::Value GetDeviceInfoJson() const override;
    Json::Value GetDeviceStateJson() const override;

    dbus::ResultCode RequestSet(const std::string& requestJson) override;
    void requestGetAllState();

    // Child device 관리
    const std::map<std::string, std::shared_ptr<ZigbeeChildDevice>>& getChildDeviceMap() const;
    bool hasChildDevice();

protected:
    // Child device가 parent의 protected 멤버에 접근할 수 있도록 함
    bool jsonHasValue(const Json::Value& json, const std::string& key);

    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
    DBusSignalEmitter& _dbusSender = DBusSignalEmitter::GetInstance();

    zigbee::device::Type _type; // 장치 유형
    std::string _friendlyName; // 장치 이름 = _deviceId
    std::string _ieeeAddr; // 장치 IEEE 주소
    uint16_t _networkAddress; // 장치 네트워크 주소
    bool _isSupported; // 
    bool _disabled; // 
    std::vector<std::shared_ptr<ZigbeeExpose>> _exposes;
    std::vector<std::shared_ptr<ZigbeeExpose>> _options;
    Json::Value _endpoints; // TODO : data parsing
    std::optional<std::string> _powerSource; // 장치 전원 소스
    std::optional<std::string> _modelId; // 장치 모델 ID
    std::optional<std::string> _manufacturerName; // 장치 제조사 이름
    bool _interviewCompleted; // 장치 인터뷰 완료 여부
    bool _interviewing; // 장치 인터뷰 진행중 여부
    std::optional<std::string> _dateCode; // 장치 날짜 코드
    uint32_t _lastSeen = 0; // 장치 마지막 업데이트 시간
    uint8_t _linkQuality = 0; // 장치 링크 품질
    Json::Value _state; // 장치 상태
    std::string _description; // 장치 설명
    std::string _model; // 장치 모델
    std::string _vendor; // 장치 제조사
    bool _supportsOta; // 장치 OTA 지원 여부

    // Expose 추가 함수
    void addExpose(std::shared_ptr<ZigbeeExpose> expose);
    void addOption(std::shared_ptr<ZigbeeExpose> option);
private:

    Json::Value _extractDeviceData; // 단순화한 디바이스 데이터. 이 데이터를 노출 시킨다.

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

    // Child device 관리 (endpoint -> child device)
    std::map<std::string, std::shared_ptr<ZigbeeChildDevice>> _childDeviceMap;

    void updateProperties(const Json::Value& z2mDeviceJsonData);
    void distributeStateToChildren(const Json::Value& receivedState);
    ZigbeeChildDevice* getOrCreateChildDevice(const std::string& endpoint);
    void processExposes(const Json::Value& exposesJson, bool isOption);
};
