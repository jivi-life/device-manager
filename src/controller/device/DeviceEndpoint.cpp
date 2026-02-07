#include "controller/device/DeviceEndpoint.h"
#include "shared_core/util/log.h"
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

std::string DeviceEndpoint::GetInfo() {
    Json::Value infoJson = GetInfoJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    return Json::writeString(writer, infoJson);
}

std::string DeviceEndpoint::GetState() {
    Json::Value stateJson = GetStateJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    return Json::writeString(writer, stateJson);
}

int32_t DeviceEndpoint::SetState(const std::string& stateJson) {
    return SetStateImpl(stateJson);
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

void DeviceEndpoint::EmitStateNotify(const std::string& stateJson) {
    emitStateNotify(stateJson);
}

void DeviceEndpoint::EmitStateChanged(const std::string& stateJson) {
    emitStateChanged(stateJson);
}

void DeviceEndpoint::UpdateState(const Json::Value& receivedState, const Json::Value& oldState) {
    Json::Value endpointNotifyState(Json::objectValue);
    Json::Value endpointChangedState(Json::objectValue);

    for (const auto& [key, expose] : _exposes) {
        if (!expose) continue;
        std::string prop = expose->getProperty();
        if (prop.empty()) prop = key;
        if (prop.empty()) continue;

        if (receivedState.isMember(prop)) {
            endpointNotifyState[prop] = receivedState[prop];

            // 변경된 것만 changed에 추가
            if (!oldState.isMember(prop) || oldState[prop] != receivedState[prop]) {
                endpointChangedState[prop] = receivedState[prop];
            }
        }
    }

    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;

    // Notify는 항상 발생 (모든 property)
    if (!endpointNotifyState.empty()) {
        std::string notifyJsonStr = Json::writeString(writer, endpointNotifyState);
        EmitStateNotify(notifyJsonStr);
    }

    // Changed는 변경된 property만
    if (!endpointChangedState.empty()) {
        std::string changedJsonStr = Json::writeString(writer, endpointChangedState);
        EmitStateChanged(changedJsonStr);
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

Json::Value DeviceEndpoint::GetInfoJson() const {
    Json::Value json;
    json["protocolType"] = "Zigbee";
    json["deviceId"] = _deviceId;
    json["endpointId"] = _endpointId;

    // name 필드: '_'로 시작하는 endpoint는 device의 name을 반환
    std::string endpointName;
    GetEndpointName(endpointName);
    json["name"] = endpointName;

    Json::Value exposesArray(Json::arrayValue);
    for (const auto& [key, expose] : _exposes) {
        if (expose) exposesArray.append(expose->toJson());
    }
    json["exposes"] = exposesArray;

    return json;
}

Json::Value DeviceEndpoint::GetStateJson() const {
    Json::Value json;
    json["deviceId"] = _deviceId;
    json["endpointId"] = _endpointId;

    Json::Value state(Json::objectValue);
    Json::Value fullState = _getState ? _getState() : Json::Value();

    if (fullState.isMember("state") && fullState["state"].isObject()) {
        Json::Value deviceState = fullState["state"];

        for (const auto& [key, expose] : _exposes) {
            if (!expose) continue;
            std::string prop = expose->getProperty();
            if (prop.empty()) prop = key;
            if (!prop.empty() && deviceState.isMember(prop)) {
                state[prop] = deviceState[prop];
            }
        }
    }

    json["state"] = state;

    if (fullState.isMember("lastSeen")) {
        json["lastSeen"] = fullState["lastSeen"];
    }
    if (fullState.isMember("linkQuality")) {
        json["linkQuality"] = fullState["linkQuality"];
    }

    return json;
}

int32_t DeviceEndpoint::SetStateImpl(const std::string& requestJson) {
    dbus::ResultCode result = dbus::ResultCode::SUCCESS;
    try {
        Json::Value request;
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream stream(requestJson);
        if (!Json::parseFromStream(builder, stream, &request, &errors)) {
            WARN("JSON Parse Error: %s", errors.c_str());
            return static_cast<int32_t>(dbus::ResultCode::INVALID_REQUEST);
        }

        if (_exposes.empty()) {
            return static_cast<int32_t>(dbus::ResultCode::INVALID_KEY);
        }

        int requestCount = request.size();
        int successCount = 0;
        Json::Value mqttPayload;
        zigbee::expose::CheckResultCode lastErrorCode = zigbee::expose::CheckResultCode::NONE;

        std::vector<std::string> keys = request.getMemberNames();
        for (const auto& key : keys) {
            const Json::Value& value = request[key];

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
            auto [checkResult, mqttJson] = expose->validateAndPrepareMqttJson(value);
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
    // '_'로 시작하는 endpointId는 name을 가질 수 없음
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
    // '_'로 시작하는 endpointId는 device의 name과 동일한 값을 반환
    if (!_endpointId.empty() && _endpointId[0] == '_') {
        auto deviceData = DeviceDAO::GetInstance().GetDeviceByDeviceId(_deviceId);
        if (deviceData.has_value() && !deviceData->deviceName.empty()) {
            endpointName = deviceData->deviceName;
        } else {
            // device name이 없으면 deviceId를 반환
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
