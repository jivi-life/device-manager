#include "controller/device/DeviceEndpoint.h"
#include "common/util/log.h"
#include "common/dbus/dbus_defs.h"
#include "controller/device/expose/zigbee_expose_defs.h"
#include "controller/database/DeviceDAO.h"
#include <sstream>
#include <future>

DeviceEndpoint::DeviceEndpoint(GDBusConnection* connection,
                               const std::string& objectPath,
                               const std::string& endpointId,
                               const std::string& deviceId,
                               std::map<std::string, std::shared_ptr<ZigbeeExpose>> exposes,
                               GetStateCallback getState)
    : _connection(connection),
      _dbusSkeleton(nullptr),
      _dbusObjectPath(objectPath),
      _endpointId(endpointId),
      _deviceId(deviceId),
      _endpointName(endpointId),
      _exposes(std::move(exposes)),
      _getState(std::move(getState)) {
    // 저장된 endpoint name을 DB에서 읽어와서 restore
    auto endpointData = DeviceDAO::GetInstance().GetEndpointByDeviceIdAndEndpointId(deviceId, endpointId);
    if (endpointData.has_value() && !endpointData->endpointName.empty()) {
        _endpointName = endpointData->endpointName;
        LOG("Restored endpoint name: %s/%s -> %s", deviceId.c_str(), endpointId.c_str(), _endpointName.c_str());
    }
    
    if (!InitializeDBus()) {
        ERROR("Failed to initialize DBus for Endpoint: %s", endpointId.c_str());
    }
}

DeviceEndpoint::~DeviceEndpoint() {
    CleanupDBus();
}

bool DeviceEndpoint::InitializeDBus() {
    _dbusSkeleton = jivi_device_manager_endpoint_skeleton_new();
    if (!_dbusSkeleton) {
        ERROR("Failed to create JiviDeviceManagerEndpoint skeleton");
        return false;
    }

    g_signal_connect(_dbusSkeleton, "handle-get-info",
                     G_CALLBACK(OnHandleGetInfo), this);
    g_signal_connect(_dbusSkeleton, "handle-get-state",
                     G_CALLBACK(OnHandleGetState), this);
    g_signal_connect(_dbusSkeleton, "handle-set-state",
                     G_CALLBACK(OnHandleSetState), this);
    g_signal_connect(_dbusSkeleton, "handle-set-name",
                     G_CALLBACK(OnHandleSetName), this);
    g_signal_connect(_dbusSkeleton, "handle-get-name",
                     G_CALLBACK(OnHandleGetName), this);

    GError* error = nullptr;
    if (!g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton),
                                          _connection,
                                          _dbusObjectPath.c_str(),
                                          &error)) {
        ERROR("Failed to export Endpoint DBus interface at %s: %s",
              _dbusObjectPath.c_str(), error->message);
        g_error_free(error);
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
        return false;
    }

    LOG("Endpoint DBus interface exported at %s", _dbusObjectPath.c_str());
    return true;
}

void DeviceEndpoint::CleanupDBus() {
    if (_dbusSkeleton) {
        LOG("Endpoint DBus interface unexported at %s", _dbusObjectPath.c_str());
        g_dbus_interface_skeleton_unexport(G_DBUS_INTERFACE_SKELETON(_dbusSkeleton));
        g_object_unref(_dbusSkeleton);
        _dbusSkeleton = nullptr;
    }
}

void DeviceEndpoint::EmitStateNotify(const std::string& stateJson) {
    if (_dbusSkeleton) {
        jivi_device_manager_endpoint_emit_state_notify(
            JIVI_DEVICE_MANAGER_ENDPOINT(_dbusSkeleton), stateJson.c_str());
    }
}

void DeviceEndpoint::EmitStateChanged(const std::string& stateJson) {
    if (_dbusSkeleton) {
        jivi_device_manager_endpoint_emit_state_changed(
            JIVI_DEVICE_MANAGER_ENDPOINT(_dbusSkeleton), stateJson.c_str());
    }
}

void DeviceEndpoint::UpdateState(const Json::Value& receivedState) {
    if (!_getState) return;
    
    Json::Value fullStateJson = _getState();
    Json::Value oldState = fullStateJson.isMember("state") ? fullStateJson["state"] : Json::Value(Json::objectValue);
    
    Json::Value endpointNotifyState(Json::objectValue);
    Json::Value endpointChangedState(Json::objectValue);
    
    // 이 endpoint와 관련된 property만 필터링하고 변경 여부 확인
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
    
    // name 필드 추가: '_'로 시작하는 endpoint는 device의 name을 반환
    std::string endpointName;
    GetName(endpointName);
    json["name"] = endpointName;

    Json::Value exposesArray(Json::arrayValue);
    for (const auto& [key, expose] : _exposes) {
        (void)key;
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

int32_t DeviceEndpoint::SetState(const std::string& requestJson) {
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

gboolean DeviceEndpoint::OnHandleGetInfo(JiviDeviceManagerEndpoint* object,
                                        GDBusMethodInvocation* invocation,
                                        gpointer user_data) {
    auto* self = static_cast<DeviceEndpoint*>(user_data);
    Json::Value infoJson = self->GetInfoJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    std::string jsonStr = Json::writeString(writer, infoJson);
    jivi_device_manager_endpoint_complete_get_info(object, invocation, jsonStr.c_str());
    return TRUE;
}

gboolean DeviceEndpoint::OnHandleGetState(JiviDeviceManagerEndpoint* object,
                                         GDBusMethodInvocation* invocation,
                                         gpointer user_data) {
    auto* self = static_cast<DeviceEndpoint*>(user_data);
    Json::Value stateJson = self->GetStateJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    std::string jsonStr = Json::writeString(writer, stateJson);
    jivi_device_manager_endpoint_complete_get_state(object, invocation, jsonStr.c_str());
    return TRUE;
}

gboolean DeviceEndpoint::OnHandleSetState(JiviDeviceManagerEndpoint* object,
                                         GDBusMethodInvocation* invocation,
                                         const gchar* stateJson,
                                         gpointer user_data) {
    auto* self = static_cast<DeviceEndpoint*>(user_data);
    int32_t resultCode = self->SetState(std::string(stateJson ? stateJson : ""));
    jivi_device_manager_endpoint_complete_set_state(object, invocation, resultCode);
    return TRUE;
}

dbus::ResultCode DeviceEndpoint::SetName(const std::string& endpointName) {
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

dbus::ResultCode DeviceEndpoint::GetName(std::string& endpointName) const {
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
    if (_dbusSkeleton) {
        jivi_device_manager_endpoint_emit_name_changed(
            JIVI_DEVICE_MANAGER_ENDPOINT(_dbusSkeleton), endpointName.c_str());
    }
}

gboolean DeviceEndpoint::OnHandleSetName(JiviDeviceManagerEndpoint* object,
                                         GDBusMethodInvocation* invocation,
                                         const gchar* arg_deviceName,
                                         gpointer user_data) {
    auto* self = static_cast<DeviceEndpoint*>(user_data);
    LOG("[DBus] SetName called for endpoint: %s/%s, name: %s", 
        self->_deviceId.c_str(), self->_endpointId.c_str(), arg_deviceName ? arg_deviceName : "null");

    dbus::ResultCode result = self->SetName(std::string(arg_deviceName ? arg_deviceName : ""));
    jivi_device_manager_endpoint_complete_set_name(object, invocation, static_cast<gint>(result));
    return TRUE;
}

gboolean DeviceEndpoint::OnHandleGetName(JiviDeviceManagerEndpoint* object,
                                        GDBusMethodInvocation* invocation,
                                        gpointer user_data) {
    auto* self = static_cast<DeviceEndpoint*>(user_data);
    LOG("[DBus] GetName called for endpoint: %s/%s", self->_deviceId.c_str(), self->_endpointId.c_str());

    std::string endpointName;
    dbus::ResultCode result = self->GetName(endpointName);
    jivi_device_manager_endpoint_complete_get_name(object, invocation, endpointName.c_str(), static_cast<gint>(result));
    return TRUE;
}
