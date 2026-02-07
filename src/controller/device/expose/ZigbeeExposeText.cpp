#include "controller/device/expose/ZigbeeExposeText.h"
#include "shared_core/util/log.h"

ZigbeeExposeText::ZigbeeExposeText(int access, const std::string& description, const std::string& label,
                                   const std::string& property,
                                   const std::optional<std::string>& category,
                                   const std::optional<std::string>& endpoint)
    : ZigbeeExpose(access, description, label, property, zigbee::expose::Type::TEXT, category, endpoint) {
}

std::shared_ptr<ZigbeeExposeText> ZigbeeExposeText::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        return std::make_shared<ZigbeeExposeText>(access, description, label, property, category, endpoint);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeText from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeText::toJson() const {
    Json::Value json;
    json["access"] = _access;
    json["description"] = _description;
    json["label"] = _label;
    json["property"] = _property;
    json["type"] = "text";

    if (_category.has_value()) {
        json["category"] = _category.value();
    }
    if (_endpoint.has_value()) {
        json["endpoint"] = _endpoint.value();
    }

    return json;
}

std::pair<zigbee::expose::CheckResultCode, Json::Value> ZigbeeExposeText::validateAndPrepareMqttJson(const Json::Value& value) const {
    // Text는 SET이 없을 것으로 예상
    // TODO: Implement actual MQTT JSON preparation logic if needed
    if (!value.isString()) {
        return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
    }
    
    Json::Value mqttJson;
    mqttJson[_property] = value;
    return {zigbee::expose::CheckResultCode::OK, mqttJson};
}
