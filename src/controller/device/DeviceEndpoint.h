#pragma once

#include <functional>
#include <memory>
#include <string>
#include <map>

#include <sdbus-c++/sdbus-c++.h>
#include <json/json.h>

#include "shared_core/dbus/devicemanager/server/DeviceManager.Endpoint-glue.h"
#include "shared_core/util/dbus_defs.h"
#include "controller/device/expose/ZigbeeExpose.h"
#include "mqtt/MqttAdapter.h"

class DeviceEndpoint : public sdbus::AdaptorInterfaces<com::jivi::DeviceManager::Endpoint_adaptor> {
public:
    using GetStateCallback = std::function<Json::Value()>;

    DeviceEndpoint(sdbus::IConnection& connection,
                  const std::string& objectPath,
                  const std::string& endpointId,
                  const std::string& deviceId,
                  std::map<std::string, std::shared_ptr<ZigbeeExpose>> exposes,
                  GetStateCallback getState);
    ~DeviceEndpoint();

    std::string GetEndpointId() const { return _endpointId; }
    std::string GetDbusObjectPath() const { return _dbusObjectPath; }

    void EmitStateNotify(const std::string& stateJson);
    void EmitStateChanged(const std::string& stateJson);

    // State 업데이트를 위한 메서드
    void UpdateState(const Json::Value& receivedState, const Json::Value& oldState);
    bool HasProperty(const std::string& property) const;

    // DBus 메서드에서 사용할 JSON 생성
    Json::Value GetInfoJson() const;

    // Endpoint name 관련
    dbus::ResultCode SetEndpointName(const std::string& endpointName);
    dbus::ResultCode GetEndpointName(std::string& endpointName) const;
    void EmitNameChanged(const std::string& endpointName);

private:
    // DBus adaptor 가상 함수 구현
    std::string GetInfo() override;
    std::string GetState() override;
    int32_t SetState(const std::string& stateJson) override;
    int32_t SetName(const std::string& deviceName) override;
    std::tuple<std::string, int32_t> GetName() override;

    Json::Value GetStateJson() const;
    int32_t SetStateImpl(const std::string& requestJson);

    std::string _dbusObjectPath;
    std::string _endpointId;
    std::string _deviceId;
    std::string _endpointName;  // 사용자가 설정한 엔드포인트 이름

    std::map<std::string, std::shared_ptr<ZigbeeExpose>> _exposes;
    GetStateCallback _getState;

    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
};
