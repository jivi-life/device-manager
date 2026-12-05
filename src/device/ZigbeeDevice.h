#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include <memory>
#include <functional>
#include "device/DeviceBase.h"
#include "device/zigbee_defs.h"
#include "device/DeviceEndpoint.h"
#include "database/DeviceSnapshot.h"
#include "mqtt/MqttAdapter.h"
#include "jivi_core/common/util/log.h"
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/model/devicemanager/Device.h"
#include <nlohmann/json.hpp>

class ZigbeeDevice : public DeviceBase {
public:
    explicit ZigbeeDevice(const nlohmann::json& z2mDeviceJsonData);
    // DB 스냅샷으로 복원(z2m JSON 없이 구성). registrationState를 저장값 그대로 복원하며
    // Insight 재분석을 트리거하지 않는다. z2m 연결 시 update 경로로 런타임 값이 채워진다.
    explicit ZigbeeDevice(const devicedb::DeviceSnapshot& snap);
    ~ZigbeeDevice();

    void update(const nlohmann::json& z2mDeviceJsonData);

    // setter
    void setNetworkAddress(uint16_t networkAddress);
    void setDisabled(bool disabled);
    void updateState(const std::string& stateJsonString);

    // device 전역 + 모든 endpoint expose의 합집합에서 property를 검증한 뒤,
    // 통과분을 하나의 payload로 묶어 zigbee2mqtt/<deviceId>/set 으로 1회 publish 한다.
    core::ResultCode SetState(const nlohmann::json& state);

    zigbee::device::Type getType();
    jivi::model::Device GetJiviModelDevice(const std::string& locale) const override;
    std::vector<std::string> GetEndpointIds() const override;

    core::ResultCode SetEndpointName(const std::string& endpointId, const std::string& name) override;
    core::ResultCode SetEndpointLocation(const std::string& endpointId, uint64_t locationId) override;

    void requestGetAllState();


protected:
    // Child device가 parent의 protected 멤버에 접근할 수 있도록 함
    bool jsonHasValue(const nlohmann::json& json, const std::string& key);

    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();

    zigbee::device::Type _type; // 장치 유형
    std::string _friendlyName; // 장치 이름
    std::string _ieeeAddr; // 장치 IEEE 주소 = _deviceId
    uint16_t _networkAddress; // 장치 네트워크 주소
    bool _isSupported; // 
    bool _disabled; // 
    std::optional<std::string> _powerSource; // 장치 전원 소스
    std::optional<std::string> _modelId; // 장치 모델 ID
    std::optional<std::string> _manufacturerName; // 장치 제조사 이름
    std::optional<std::string> _dateCode; // 장치 날짜 코드
    uint32_t _lastSeen = 0; // 장치 마지막 업데이트 시간
    uint8_t _linkQuality = 0; // 장치 링크 품질
    nlohmann::json _state = nlohmann::json::object(); // 장치 상태
    std::string _description; // 장치 설명
    std::string _model; // 장치 모델
    std::string _vendor; // 장치 제조사
    bool _supportsOta; // 장치 OTA 지원 여부

    // device 전역 expose (특정 제어점에 속하지 않는 진단/설정/센서 값). key = property(없으면 label).
    std::map<std::string, jivi::model::Expose> _deviceExposes;
    std::map<std::string, std::unique_ptr<DeviceEndpoint>> _endpointObjects;

private:
    // property로 device 전역 + endpoint expose를 통합 조회.
    const jivi::model::Expose* findExpose(const std::string& property) const;

    // momentary(순간) 이벤트 property 여부. 이런 property는 상태(state)가 아니라 이벤트라
    // 값이 같아도 매번 발행해야 한다(예: 버튼/리모컨의 z2m "action").
    bool isEventProperty(const std::string& key) const;

    // TODO [검토] : 임시 유지.
    std::optional<std::string> _swBuildId; // 장치 소프트웨어 빌드 ID
    std::optional<uint16_t> _manufacturerID; // 장치 제조사 ID
    std::optional<uint32_t> _appVersion; // 장치 애플리케이션 버전
    std::optional<uint32_t> _stackVersion; // 장치 스택 버전
    std::optional<uint32_t> _zclVersion; // 장치 ZCL 버전
    std::optional<uint32_t> _hwVersion; // 장치 하드웨어 버전
    std::map<std::string, std::string> _meta; // 장치 메타 데이터
    int _checkinInterval = -1; // 장치 체크인 간격
    uint32_t _pendingRequestTimeout = 0; // 장치 대기 요청 제한 시간

    void updateProperties(const nlohmann::json& z2mDeviceJsonData);

    // interviewing 상태에서 z2m 인터뷰가 완료되면 insighting으로 전이하고 분석을 요청한다.
    void maybeAdvanceFromInterview(const nlohmann::json& z2mDeviceJsonData);

    // Endpoint 오브젝트 관리
    void BuildEndpoints(const nlohmann::json& exposesJson, const nlohmann::json& optionsJson);

    // 현재 in-memory base 스냅샷(type/model/vendor/exposes/endpoint)을 DB에 persist.
    void persistSnapshot() const;
};
