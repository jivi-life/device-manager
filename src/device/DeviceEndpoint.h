#pragma once

#include <functional>
#include <memory>
#include <string>
#include <map>
#include <json/json.h>
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/model/devicemanager/Device.h"
#include "device/expose/ZigbeeExpose.h"
#include "mqtt/MqttAdapter.h"

class DeviceEndpoint {
public:
    using GetStateCallback = std::function<Json::Value()>;

    DeviceEndpoint(const std::string& endpointId,
                   const std::string& deviceId,
                   std::map<std::string, std::shared_ptr<ZigbeeExpose>> exposes,
                   GetStateCallback getState);
    ~DeviceEndpoint() = default;

    std::string GetEndpointId() const { return _endpointId; }

    // MQTT에서 수신한 상태 업데이트 처리 + SSE 발행
    void UpdateState(const Json::Value& receivedState, const Json::Value& oldState);
    bool HasProperty(const std::string& property) const;

    // HTTP 핸들러에서 호출: nlohmann::json 형태의 state 요청
    core::ResultCode SetState(const nlohmann::json& stateJson);

    core::ResultCode SetEndpointName(const std::string& endpointName);
    core::ResultCode GetEndpointName(std::string& endpointName) const;

    // 전체 jivi::model::Endpoint 구조 반환 (DeviceManager::GetAllDevices 에서 사용)
    jivi::model::Endpoint BuildEndpoint() const;

private:
    void EmitStateNotify(const nlohmann::json& state);

    static nlohmann::json jsonValueToNlohmann(const Json::Value& val);

    std::string _endpointId;
    std::string _deviceId;
    std::string _endpointName;

    std::map<std::string, std::shared_ptr<ZigbeeExpose>> _exposes;
    GetStateCallback _getState;

    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
};
