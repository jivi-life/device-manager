#include "controller/device/DeviceEndpoint.h"
#include "shared_core/common/util/log.h"
#include "controller/device/expose/zigbee_expose_defs.h"
#include "controller/database/DeviceDAO.h"
#include <sstream>
#include <future>

DeviceEndpoint::DeviceEndpoint(sdbus::IConnection& connection,
                               const std::string& objectPath,
                               const std::string& endpointId,
                               const std::string& deviceId,
                               std::map<std::string, std::shared_ptr<ZigbeeExpose>> exposes,
                               GetStateCallback getState)
    : AdaptorInterfaces(connection, sdbus::ObjectPath{objectPath})
    , _dbusObjectPath(objectPath)
    , _endpointId(endpointId)
    , _deviceId(deviceId)
    , _endpointName(endpointId)
    , _exposes(std::move(exposes))
    , _getState(std::move(getState)) {
    // 저장된 endpoint name을 DB에서 읽어와서 restore
    auto endpointData = DeviceDAO::GetInstance().GetEndpointByDeviceIdAndEndpointId(deviceId, endpointId);
    if (endpointData.has_value() && !endpointData->endpointName.empty()) {
        _endpointName = endpointData->endpointName;
        LOG("Restored endpoint name: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), _endpointName.c_str());
    }

    registerAdaptor();
    LOG("Endpoint DBus interface exported at %s", _dbusObjectPath.c_str());
}

DeviceEndpoint::~DeviceEndpoint() {
    unregisterAdaptor();
}

// --- D-Bus adaptor overrides ---

EndpointInfoDBus DeviceEndpoint::GetInfo() {
    std::string endpointName;
    GetEndpointName(endpointName);

    std::vector<ExposeInfoDBus> exposesVec;
    for (const auto& [key, expose] : _exposes) {
        if (expose) exposesVec.push_back(expose->toExposeInfo());
    }

    return EndpointInfoDBus{
        std::string("Zigbee"),
        _deviceId,
        _endpointId,
        std::move(endpointName),
        std::move(exposesVec)
    };
}

EndpointStateDBus DeviceEndpoint::GetState() {
    return BuildEndpointState();
}

int32_t DeviceEndpoint::SetState(const StateVariantMap& stateMap) {
    return SetStateImpl(stateMap);
}

int32_t DeviceEndpoint::SetName(const std::string& deviceName) {
    LOG("[DBus] SetName called for endpoint: %s/%s, name: %s", _deviceId.c_str(), _endpointId.c_str(), deviceName.c_str());
    return static_cast<int32_t>(SetEndpointName(deviceName));
}

std::tuple<std::string, int32_t> DeviceEndpoint::GetName() {
    LOG("[DBus] GetName called for endpoint: %s/%s", _deviceId.c_str(), _endpointId.c_str());
    std::string endpointName;
    dbus::ResultCode result = GetEndpointName(endpointName);
    return {endpointName, static_cast<int32_t>(result)};
}

// --- Signals ---

void DeviceEndpoint::EmitStateNotify(const StateVariantMap& state) {
    emitStateNotify(state);
}

void DeviceEndpoint::EmitStateChanged(const StateVariantMap& state) {
    emitStateChanged(state);
}

// --- State update from MQTT ---

sdbus::Variant DeviceEndpoint::jsonValueToVariant(const Json::Value& val) {
    if (val.isBool())       return sdbus::Variant(val.asBool());
    if (val.isInt())        return sdbus::Variant(static_cast<int32_t>(val.asInt()));
    if (val.isDouble())     return sdbus::Variant(val.asDouble());
    if (val.isString())     return sdbus::Variant(val.asString());
    // Fallback: convert to string representation
    Json::StreamWriterBuilder w;
    w["indentation"] = "";
    return sdbus::Variant(Json::writeString(w, val));
}

StateVariantMap DeviceEndpoint::jsonToVariantMap(const Json::Value& jsonObj) {
    StateVariantMap result;
    if (!jsonObj.isObject()) return result;
    for (const auto& key : jsonObj.getMemberNames()) {
        result[key] = jsonValueToVariant(jsonObj[key]);
    }
    return result;
}

void DeviceEndpoint::UpdateState(const Json::Value& receivedState, const Json::Value& oldState) {
    StateVariantMap endpointNotifyState;
    StateVariantMap endpointChangedState;

    for (const auto& [key, expose] : _exposes) {
        if (!expose) continue;
        std::string prop = expose->getProperty();
        if (prop.empty()) prop = key;
        if (prop.empty()) continue;

        if (receivedState.isMember(prop)) {
            endpointNotifyState[prop] = jsonValueToVariant(receivedState[prop]);

            if (!oldState.isMember(prop) || oldState[prop] != receivedState[prop]) {
                endpointChangedState[prop] = jsonValueToVariant(receivedState[prop]);
            }
        }
    }

    if (!endpointNotifyState.empty()) {
        EmitStateNotify(endpointNotifyState);
    }

    if (!endpointChangedState.empty()) {
        EmitStateChanged(endpointChangedState);
    }
}

bool DeviceEndpoint::HasProperty(const std::string& property) const {
    for (const auto& [key, expose] : _exposes) {
        if (!expose) continue;
        if (expose->getProperty() == property || key == property) {
            return true;
        }
    }
    return false;
}

// --- Build state struct ---

EndpointStateDBus DeviceEndpoint::BuildEndpointState() const {
    StateVariantMap stateMap;
    Json::Value fullState = _getState ? _getState() : Json::Value();

    if (fullState.isMember("state") && fullState["state"].isObject()) {
        Json::Value deviceState = fullState["state"];

        for (const auto& [key, expose] : _exposes) {
            if (!expose) continue;
            std::string prop = expose->getProperty();
            if (prop.empty()) prop = key;
            if (!prop.empty() && deviceState.isMember(prop)) {
                stateMap[prop] = jsonValueToVariant(deviceState[prop]);
            }
        }
    }

    uint32_t lastSeen = 0;
    uint8_t linkQuality = 0;
    if (fullState.isMember("lastSeen"))    lastSeen = fullState["lastSeen"].asUInt();
    if (fullState.isMember("linkQuality")) linkQuality = static_cast<uint8_t>(fullState["linkQuality"].asUInt());

    return EndpointStateDBus{_deviceId, _endpointId, std::move(stateMap), lastSeen, linkQuality};
}

// --- SetState implementation ---

int32_t DeviceEndpoint::SetStateImpl(const StateVariantMap& requestMap) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    try {
        if (_exposes.empty()) {
            return static_cast<int32_t>(dbus::ResultCode::INVALID_KEY);
        }

        int requestCount = static_cast<int>(requestMap.size());
        int successCount = 0;
        Json::Value mqttPayload;
        zigbee::expose::CheckResultCode lastErrorCode = zigbee::expose::CheckResultCode::NONE;

        for (const auto& [key, variant] : requestMap) {
            std::shared_ptr<ZigbeeExpose> expose = nullptr;
            auto itExpose = _exposes.find(key);
            if (itExpose != _exposes.end()) {
                expose = itExpose->second;
            }
            if (!expose) {
                lastErrorCode = lastErrorCode | zigbee::expose::CheckResultCode::INVALID_KEY;
                continue;
            }
            if (!expose->hasSetAccess()) {
                lastErrorCode = lastErrorCode | zigbee::expose::CheckResultCode::NO_ACCESS_SET;
                continue;
            }

            // Convert sdbus::Variant to Json::Value for existing validation
            Json::Value jsonValue;
            try {
                jsonValue = Json::Value(variant.get<std::string>());
            } catch (...) {
                try { jsonValue = Json::Value(variant.get<int32_t>()); } catch (...) {
                try { jsonValue = Json::Value(variant.get<double>());  } catch (...) {
                try { jsonValue = Json::Value(variant.get<bool>());    } catch (...) {
                    lastErrorCode = lastErrorCode | zigbee::expose::CheckResultCode::INVALID_VALUE;
                    continue;
                }}}
            }

            auto [checkResult, mqttJson] = expose->validateAndPrepareMqttJson(jsonValue);
            if (checkResult == zigbee::expose::CheckResultCode::OK) {
                for (const auto& memberName : mqttJson.getMemberNames()) {
                    mqttPayload[memberName] = mqttJson[memberName];
                }
                successCount++;
            } else {
                lastErrorCode = lastErrorCode | checkResult;
            }
        }

        if (successCount > 0) {
            std::string topic = "zigbee2mqtt/" + _deviceId + "/set";
            std::future<std::string> future = _mqttAdapter.publishWithSetResponse(topic, mqttPayload);
            (void)future.get();
            result = successCount == requestCount ? dbus::ResultCode::SUCCESS : dbus::ResultCode::SUCCESS_WITH_PARTIAL_FAILURE;
        } else {
            if ((lastErrorCode & zigbee::expose::CheckResultCode::INVALID_KEY) == zigbee::expose::CheckResultCode::INVALID_KEY) {
                result = dbus::ResultCode::INVALID_KEY;
            } else if ((lastErrorCode & zigbee::expose::CheckResultCode::INVALID_VALUE) == zigbee::expose::CheckResultCode::INVALID_VALUE) {
                result = dbus::ResultCode::INVALID_VALUE;
            } else if ((lastErrorCode & zigbee::expose::CheckResultCode::NO_ACCESS_SET) == zigbee::expose::CheckResultCode::NO_ACCESS_SET) {
                result = dbus::ResultCode::NO_ACCESS;
            } else {
                result = dbus::ResultCode::INVALID_REQUEST;
            }
        }
    } catch (const std::exception& e) {
        WARN("Invalid request: %s", e.what());
        result = dbus::ResultCode::INVALID_REQUEST;
    }
    return static_cast<int32_t>(result);
}

dbus::ResultCode DeviceEndpoint::SetEndpointName(const std::string& endpointName) {
    if (!_endpointId.empty() && _endpointId[0] == '_') {
        return dbus::ResultCode::INVALID_REQUEST;
    }

    if (_endpointName != endpointName) {
        _endpointName = endpointName;
        DeviceDAO::GetInstance().InsertOrUpdateEndpointIdName(_deviceId, _endpointId, endpointName);
        EmitNameChanged(endpointName);
        LOG("Endpoint name updated: %s/%s -> %s", _deviceId.c_str(), _endpointId.c_str(), endpointName.c_str());
    }
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode DeviceEndpoint::GetEndpointName(std::string& endpointName) const {
    if (!_endpointId.empty() && _endpointId[0] == '_') {
        auto deviceData = DeviceDAO::GetInstance().GetDeviceByDeviceId(_deviceId);
        if (deviceData.has_value() && !deviceData->deviceName.empty()) {
            endpointName = deviceData->deviceName;
        } else {
            endpointName = _deviceId;
        }
        return dbus::ResultCode::SUCCESS;
    }

    endpointName = _endpointName;
    return dbus::ResultCode::SUCCESS;
}

void DeviceEndpoint::EmitNameChanged(const std::string& endpointName) {
    emitNameChanged(endpointName);
}
