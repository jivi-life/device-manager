#include "device/DeviceEndpoint.h"
#include "jivi_core/common/util/log.h"
#include "device/expose/zigbee_expose_defs.h"
#include "database/DeviceDAO.h"
#include "controller/ControllerBase.h"
#include <future>
#include <sstream>

namespace {

bool hasCustomEndpointName(const std::string& endpointId, const std::string& endpointName) {
    if (endpointId.empty() || endpointId[0] == '_') return true;
    return endpointName != endpointId;
}

} // namespace

DeviceEndpoint::DeviceEndpoint(const std::string& endpointId,
                               const std::string& deviceId,
                               std::map<std::string, std::shared_ptr<ZigbeeExpose>> exposes,
                               GetStateCallback getState)
    : _endpointId(endpointId)
    , _deviceId(deviceId)
    , _endpointName(endpointId)
    , _exposes(std::move(exposes))
    , _getState(std::move(getState))
{
    auto endpointData = DeviceDAO::GetInstance().GetEndpointByDeviceIdAndEndpointId(deviceId, endpointId);
    if (endpointData.has_value() && !endpointData->endpointName.empty()) {
        _endpointName = endpointData->endpointName;
        LOG("Restored endpoint name: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), _endpointName.c_str());
    }
}

nlohmann::json DeviceEndpoint::jsonValueToNlohmann(const Json::Value& val)
{
    if (val.isBool())   return val.asBool();
    if (val.isInt())    return val.asInt();
    if (val.isDouble()) return val.asDouble();
    if (val.isString()) return val.asString();
    if (val.isArray()) {
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& v : val) arr.push_back(jsonValueToNlohmann(v));
        return arr;
    }
    if (val.isObject()) {
        nlohmann::json obj;
        for (const auto& k : val.getMemberNames())
            obj[k] = jsonValueToNlohmann(val[k]);
        return obj;
    }
    return nullptr;
}

void DeviceEndpoint::EmitStateNotify(const nlohmann::json& state)
{
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("StateChanged",
            {{"deviceId", _deviceId}, {"endpointId", _endpointId}, {"state", state}});
}

void DeviceEndpoint::UpdateState(const Json::Value& receivedState, const Json::Value& /*oldState*/)
{
    nlohmann::json notifyState;
    for (const auto& [key, expose] : _exposes) {
        if (!expose) continue;
        std::string prop = expose->getProperty();
        if (prop.empty()) prop = key;
        if (prop.empty()) continue;
        if (receivedState.isMember(prop)) {
            notifyState[prop] = jsonValueToNlohmann(receivedState[prop]);
        }
    }
    if (!notifyState.empty())
        EmitStateNotify(notifyState);
}

bool DeviceEndpoint::HasProperty(const std::string& property) const
{
    for (const auto& [key, expose] : _exposes) {
        if (!expose) continue;
        if (expose->getProperty() == property || key == property) return true;
    }
    return false;
}

core::ResultCode DeviceEndpoint::SetState(const nlohmann::json& stateJson)
{
    try {
        if (_exposes.empty()) return core::ResultCode::INVALID_KEY;

        int requestCount = static_cast<int>(stateJson.size());
        int successCount = 0;
        Json::Value mqttPayload;
        zigbee::expose::CheckResultCode lastErrorCode = zigbee::expose::CheckResultCode::NONE;

        for (auto it = stateJson.begin(); it != stateJson.end(); ++it) {
            std::string key = it.key();
            auto itExpose = _exposes.find(key);
            if (itExpose == _exposes.end() || !itExpose->second) {
                lastErrorCode = lastErrorCode | zigbee::expose::CheckResultCode::INVALID_KEY;
                continue;
            }
            auto& expose = itExpose->second;
            if (!expose->hasSetAccess()) {
                lastErrorCode = lastErrorCode | zigbee::expose::CheckResultCode::NO_ACCESS_SET;
                continue;
            }

            // nlohmann::json -> Json::Value for existing validation
            Json::Value jsonValue;
            const auto& v = it.value();
            if (v.is_boolean())  jsonValue = v.get<bool>();
            else if (v.is_number_integer()) jsonValue = v.get<int32_t>();
            else if (v.is_number_float())   jsonValue = v.get<double>();
            else if (v.is_string())         jsonValue = v.get<std::string>();
            else {
                lastErrorCode = lastErrorCode | zigbee::expose::CheckResultCode::INVALID_VALUE;
                continue;
            }

            auto [checkResult, mqttJson] = expose->validateAndPrepareMqttJson(jsonValue);
            if (checkResult == zigbee::expose::CheckResultCode::OK) {
                for (const auto& memberName : mqttJson.getMemberNames())
                    mqttPayload[memberName] = mqttJson[memberName];
                successCount++;
            } else {
                lastErrorCode = lastErrorCode | checkResult;
            }
        }

        if (successCount > 0) {
            std::string topic = "zigbee2mqtt/" + _deviceId + "/set";
            auto future = _mqttAdapter.publishWithSetResponse(topic, mqttPayload);
            (void)future.get();
            return successCount == requestCount
                ? core::ResultCode::SUCCESS
                : core::ResultCode::SUCCESS_WITH_PARTIAL_FAILURE;
        }

        if ((lastErrorCode & zigbee::expose::CheckResultCode::INVALID_KEY) == zigbee::expose::CheckResultCode::INVALID_KEY)
            return core::ResultCode::INVALID_KEY;
        if ((lastErrorCode & zigbee::expose::CheckResultCode::INVALID_VALUE) == zigbee::expose::CheckResultCode::INVALID_VALUE)
            return core::ResultCode::INVALID_VALUE;
        if ((lastErrorCode & zigbee::expose::CheckResultCode::NO_ACCESS_SET) == zigbee::expose::CheckResultCode::NO_ACCESS_SET)
            return core::ResultCode::NO_ACCESS;
        return core::ResultCode::INVALID_REQUEST;

    } catch (const std::exception& e) {
        WARN("SetState failed: %s", e.what());
        return core::ResultCode::INVALID_REQUEST;
    }
}

jivi::model::Endpoint DeviceEndpoint::BuildEndpoint() const
{
    jivi::model::Endpoint ep;
    ep.protocolType = "Zigbee";
    ep.deviceId     = _deviceId;
    ep.endpointId   = _endpointId;
    GetEndpointName(ep.name);

    for (const auto& [key, expose] : _exposes) {
        if (!expose) continue;
        ep.exposes.push_back(expose->toExposeInfo());
    }

    // state 빌드
    Json::Value fullState = _getState ? _getState() : Json::Value();
    nlohmann::json stateJson;
    if (fullState.isMember("state") && fullState["state"].isObject()) {
        const Json::Value& deviceState = fullState["state"];
        for (const auto& [key, expose] : _exposes) {
            if (!expose) continue;
            std::string prop = expose->getProperty();
            if (prop.empty()) prop = key;
            if (!prop.empty() && deviceState.isMember(prop))
                stateJson[prop] = jsonValueToNlohmann(deviceState[prop]);
        }
    }
    ep.state = stateJson;
    if (fullState.isMember("lastSeen"))    ep.lastSeen    = fullState["lastSeen"].asUInt();
    if (fullState.isMember("linkQuality")) ep.linkQuality = static_cast<uint8_t>(fullState["linkQuality"].asUInt());

    return ep;
}

core::ResultCode DeviceEndpoint::SetEndpointName(const std::string& endpointName)
{
    if (!_endpointId.empty() && _endpointId[0] == '_')
        return core::ResultCode::INVALID_REQUEST;
    if (_endpointName != endpointName) {
        _endpointName = endpointName;
        DeviceDAO::GetInstance().InsertOrUpdateEndpointIdName(_deviceId, _endpointId, endpointName);
        LOG("Endpoint name updated: %s/%s -> %s", _deviceId.c_str(), _endpointId.c_str(), endpointName.c_str());
    }
    return core::ResultCode::SUCCESS;
}

core::ResultCode DeviceEndpoint::GetEndpointName(std::string& endpointName) const
{
    if (!_endpointId.empty() && _endpointId[0] == '_') {
        auto deviceData = DeviceDAO::GetInstance().GetDeviceByDeviceId(_deviceId);
        endpointName = (deviceData.has_value() && !deviceData->deviceName.empty())
            ? deviceData->deviceName : _deviceId;
        return core::ResultCode::SUCCESS;
    }
    endpointName = _endpointName;
    return core::ResultCode::SUCCESS;
}
