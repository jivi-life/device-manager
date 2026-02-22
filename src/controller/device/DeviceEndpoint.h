#pragma once

#include <functional>
#include <memory>
#include <string>
#include <map>

#include <sdbus-c++/sdbus-c++.h>
#include <json/json.h>

#include "shared_core/dbus/devicemanager/server/DeviceManager.Endpoint-glue.h"
#include "shared_core/common/dbus_defs.h"
#include "shared_core/common/client/devicemanager/dm_types.h"
#include "controller/device/expose/ZigbeeExpose.h"
#include "mqtt/MqttAdapter.h"

using EndpointInfoDBus = sdbus::Struct<
    std::string,                    // protocolType
    std::string,                    // deviceId
    std::string,                    // endpointId
    std::string,                    // name
    std::vector<ExposeInfoDBus>     // exposes
>;

using EndpointStateDBus = sdbus::Struct<
    std::string,                                    // deviceId
    std::string,                                    // endpointId
    std::map<std::string, sdbus::Variant>,          // state
    uint32_t,                                       // lastSeen
    uint8_t                                         // linkQuality
>;

using StateVariantMap = std::map<std::string, sdbus::Variant>;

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

    void EmitStateNotify(const StateVariantMap& state);
    void EmitStateChanged(const StateVariantMap& state);

    void UpdateState(const Json::Value& receivedState, const Json::Value& oldState);
    bool HasProperty(const std::string& property) const;

    dbus::ResultCode SetEndpointName(const std::string& endpointName);
    dbus::ResultCode GetEndpointName(std::string& endpointName) const;
    void EmitNameChanged(const std::string& endpointName);

private:
    EndpointInfoDBus GetInfo() override;
    EndpointStateDBus GetState() override;
    int32_t SetState(const StateVariantMap& stateMap) override;
    int32_t SetName(const std::string& deviceName) override;
    std::tuple<std::string, int32_t> GetName() override;

    EndpointStateDBus BuildEndpointState() const;
    int32_t SetStateImpl(const StateVariantMap& requestMap);

    static sdbus::Variant jsonValueToVariant(const Json::Value& val);
    static StateVariantMap jsonToVariantMap(const Json::Value& jsonObj);

    std::string _dbusObjectPath;
    std::string _endpointId;
    std::string _deviceId;
    std::string _endpointName;

    std::map<std::string, std::shared_ptr<ZigbeeExpose>> _exposes;
    GetStateCallback _getState;

    MqttAdapter& _mqttAdapter = MqttAdapter::GetInstance();
};
