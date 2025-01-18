#include "controller/ZigbeeController.h"

ZigbeeController::ZigbeeController() {
    // Constructor implementation
    LOG("Creating Zigbee Controller");
    restoreData();
    registerMqttCallback();
}

ZigbeeController::~ZigbeeController() {
    LOG("Destroying Zigbee Controller");
}

void ZigbeeController::restoreData() {
    LOG("Restoring Zigbee Controller Data");
    // TODO [backup]
}

void ZigbeeController::registerMqttCallback() {
    LOG("Registering Zigbee Controller Mqtt Callback");
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/devices", [this](const std::string& topic, const std::string& message) {
        this->onDevices(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/response/device/remove", [this](const std::string& topic, const std::string& message) {
        this->onDeviceRemove(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/response/permit_join", [this](const std::string& topic, const std::string& message) {
        this->onPermitJoin(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/event", [this](const std::string& topic, const std::string& message) {
        this->onEvent(topic, message);
    });
    _mqttAdapter.registerCallback("zigbee2mqtt/bridge/state", [this](const std::string& topic, const std::string& message) {
        this->onState(topic, message);
    });
    _mqttAdapter.registerCallback("onDeviceState", [this](const std::string& topic, const std::string& message) {
        this->onDeviceState(topic, message);
    });

    _mqttAdapter.connect();
}

std::vector<std::string> ZigbeeController::getDeviceIdList() {
    std::vector<std::string> deviceIdList;
    for(const auto& device : _devices) {
        deviceIdList.push_back(device.first);
    }
    return deviceIdList;
}

void ZigbeeController::startPermitJoin(const int32_t& time) {
    LOG("Start Permit Join");
    json payload;
    payload["value"] = true;
    if(time > 0) {
        payload["time"] = time;
    }else{
        payload["time"] = 30;
    }
    _mqttAdapter.publish("zigbee2mqtt/bridge/request/permit_join", payload.dump());
}

void ZigbeeController::stopPermitJoin() {
    LOG("Stop Permit Join");
    _mqttAdapter.publish("zigbee2mqtt/bridge/request/permit_join", "{\"value\":false}");
}

// FOR TEST
void ZigbeeController::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    
}
// FOR TEST
void ZigbeeController::TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) {
    
}

void ZigbeeController::onDevices(const std::string& topic, const std::string& message) {
    // LOG("Devices: %s", message.c_str());
    try {
        // JSON 문자열을 JSON 객체로 파싱
        json devicesJson = json::parse(message);
        // JSON 배열 반복 처리
        for (const auto& deviceJson : devicesJson) {
            // 필수 필드 검증
            if (!deviceJson.contains("friendly_name") || 
                !deviceJson.contains("ieee_address") || 
                !deviceJson.contains("type") ||
                !deviceJson.contains("network_address")) {
                ERROR("Missing required fields in device data");
                continue;
            }

            std::string friendlyName = deviceJson["friendly_name"].get<std::string>();
            // 이미 존재하는 디바이스 스킵
            if(_devices.find(friendlyName) != _devices.end()) {
                continue;
            }

            // 디바이스 타입 변환
            zigbee::device::Type type = zigbee::device::Type::UNKNOWN;
            std::string typeStr = deviceJson["type"].get<std::string>();
            if (typeStr == "Coordinator") {
                type = zigbee::device::Type::COORDINATOR;
                // 코디네이터는 Device로 등록 관리 안함
                continue;
            } else if (typeStr == "Router") {
                type = zigbee::device::Type::ROUTER;
            } else if (typeStr == "EndDevice") {
                type = zigbee::device::Type::ENDDEVICE;
            } else if (typeStr == "GreenPower") {
                type = zigbee::device::Type::GREENPOWER;
            } else if (typeStr == "Group") {
                type = zigbee::device::Type::GROUP;
                // 그룹은 Device로 등록 관리 안함. Z2M의 그룹 기능은 사용하지 않음
                continue;
            }

            std::string ieeeAddr = deviceJson["ieee_address"].get<std::string>();
            uint16_t networkAddress = static_cast<uint16_t>(deviceJson["network_address"].get<int>());
            bool isSupported = jsonHasValue(deviceJson, "supported") ? deviceJson["supported"].get<bool>() : false;
            bool disabled = jsonHasValue(deviceJson, "disabled") ? deviceJson["disabled"].get<bool>() : false;
            bool interviewCompleted = jsonHasValue(deviceJson, "interview_completed") ? deviceJson["interview_completed"].get<bool>() : false;
            bool interviewing = jsonHasValue(deviceJson, "interviewing") ? deviceJson["interviewing"].get<bool>() : false;
            json definition = jsonHasValue(deviceJson, "definition") ? deviceJson["definition"] : json();
            json endpoints = jsonHasValue(deviceJson, "endpoints") ? deviceJson["endpoints"] : json();
            std::optional<std::string> dateCode = jsonHasValue(deviceJson, "date_code") ? std::make_optional(deviceJson["date_code"].get<std::string>()) : std::nullopt;
            std::optional<std::string> modelId = jsonHasValue(deviceJson, "model_id") ? std::make_optional(deviceJson["model_id"].get<std::string>()) : std::nullopt;
            std::optional<std::string> manufacturerName = jsonHasValue(deviceJson, "manufacturer") ? std::make_optional(deviceJson["manufacturer"].get<std::string>()) : std::nullopt;
            std::optional<std::string> powerSource = jsonHasValue(deviceJson, "power_source") ? std::make_optional(deviceJson["power_source"].get<std::string>()) : std::nullopt;

            std::unique_ptr<ZigbeeDevice> newDevice = std::make_unique<ZigbeeDevice>(
                type, friendlyName, ieeeAddr, networkAddress, isSupported, disabled, definition, endpoints, interviewCompleted, interviewing, dateCode, modelId, manufacturerName, powerSource
            );
            _devices[friendlyName] = std::move(newDevice);
            if(type != zigbee::device::Type::COORDINATOR && type != zigbee::device::Type::GROUP) {
                _mqttAdapter.addDevice(friendlyName);
                _dbusSender.EmitDeviceAdded(friendlyName);
            }
        }
    } catch (const json::parse_error& e) {
        ERROR("JSON Parse Error: %s", e.what());
    } catch (const std::exception& e) {
        ERROR("Error: %s", e.what());
    }
}

void ZigbeeController::onDeviceRemove(const std::string& topic, const std::string& message) {
    LOG("Device Remove: %s", message.c_str());
    // {"data":{"block":false,"force":true,"id":"0x70b3d52b600bd4fa"},"status":"ok","transaction":"3c3w4-1"}
    json mqttPayload = json::parse(message);
    if(mqttPayload["status"] == "ok") {
        std::string deviceId = mqttPayload["data"]["id"].get<std::string>();
        removeDevice(deviceId);
    }
}

void ZigbeeController::onPermitJoin(const std::string& topic, const std::string& message) {
    LOG("Permit Join: %s", message.c_str());
    // {"data":{"device":"0x70b3d52b600bd4fa","time":254,"value":false},"status":"ok","transaction":"rxxun-4"} OR {"data":{"time":10,"value":true},"status":"ok"}
    json mqttPayload = json::parse(message);
    if(mqttPayload["status"] == "ok") {
        bool value = mqttPayload["data"]["value"].get<bool>();
        if(value && jsonHasValue(mqttPayload["data"], "time")) {
            uint16_t time = mqttPayload["data"]["time"].get<uint16_t>();
            // TODO : timer 시작
            _dbusSender.EmitPermitJoinStarted(time);
        }else{
            // TODO : permit join 진행 중(= timer 동작 중)일때만 처리 
            _dbusSender.EmitPermitJoinEnded();
        }
    }
}

void ZigbeeController::onDeviceState(const std::string& topic, const std::string& message) {
    LOG("Device State: %s", message.c_str());
}

bool ZigbeeController::jsonHasValue(const json& json, const std::string& key) {
    return json.contains(key) && !json[key].is_null();
}

void ZigbeeController::onEvent(const std::string& topic, const std::string& message) {
    // {"data":{"friendly_name":"0x70b3d52b600bd4fa","ieee_address":"0x70b3d52b600bd4fa"},"type":"device_leave"}
    json mqttPayload = json::parse(message);
    LOG("Event type: %s", mqttPayload["type"].get<std::string>().c_str());
    if(mqttPayload["type"] == "device_leave") {
        std::string deviceId = mqttPayload["data"]["friendly_name"].get<std::string>();
        removeDevice(deviceId);
    }else if (mqttPayload["type"] == "device_joined") {
        // TODO : event 에서는 friendly_name, ieee_address 정보만 수신 되는데. 여기서 처리가 필요할까?
    }else if (mqttPayload["type"] == "device_interview") {
    }else if (mqttPayload["type"] == "device_announce") {
    }
}

void ZigbeeController::onState(const std::string& topic, const std::string& message) {
    LOG("State: %s", message.c_str());
    // {"state":"offline"} , {"state":"online"}
    json mqttPayload = json::parse(message);
    // TODO : zigbee2mqtt 의 상태 변경 이벤트 처리 (offline, online)
}

void ZigbeeController::removeDevice(const std::string& deviceId) {
    _devices.erase(deviceId);
    _dbusSender.EmitDeviceRemoved(deviceId);
}