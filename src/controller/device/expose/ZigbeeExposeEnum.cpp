#include "controller/device/expose/ZigbeeExposeEnum.h"
#include "shared_core/common/util/log.h"

ZigbeeExposeEnum::ZigbeeExposeEnum(int access, const std::string& description, const std::string& label,
                                   const std::string& property,
                                   const std::vector<Json::Value>& values,
                                   const std::optional<std::string>& category,
                                   const std::optional<std::string>& endpoint)
    : ZigbeeExpose(access, description, label, property, zigbee::expose::Type::ENUM, category, endpoint),
      _values(values) {
}

std::shared_ptr<ZigbeeExposeEnum> ZigbeeExposeEnum::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        std::vector<Json::Value> values;
        if (json.isMember("values") && json["values"].isArray()) {
            for (const auto& value : json["values"]) {
                values.push_back(value);
            }
        }

        return std::make_shared<ZigbeeExposeEnum>(access, description, label, property, values, category, endpoint);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeEnum from JSON: %s", e.what());
        return nullptr;
    }
}

dm_client::ExposeInfoDBus ZigbeeExposeEnum::toExposeInfo() const {
    std::map<std::string, sdbus::Variant> attrs;

    std::vector<std::string> valuesVec;
    for (const auto& v : _values) {
        valuesVec.push_back(v.asString());
    }
    attrs["values"] = sdbus::Variant(valuesVec);

    if (_category.has_value()) attrs["category"] = sdbus::Variant(_category.value());
    if (_endpoint.has_value()) attrs["endpoint"] = sdbus::Variant(_endpoint.value());

    return dm_client::ExposeInfoDBus{typeToString(), _property, _label, _description, _access, std::move(attrs)};
}

std::pair<zigbee::expose::CheckResultCode, Json::Value> ZigbeeExposeEnum::validateAndPrepareMqttJson(const Json::Value& value) const {
    try {
        if (_values.empty()) {
            return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
        }

        bool isValid = false;
        if (value.isNumeric()) {
            int numValue = value.asInt();
            for (const auto& v : _values) {
                if (v.isNumeric() && v.asInt() == numValue) {
                    isValid = true;
                    break;
                }
            }
        } else if (value.isString()) {
            std::string strValue = value.asString();
            for (const auto& v : _values) {
                if (v.isString() && v.asString() == strValue) {
                    isValid = true;
                    break;
                }
            }
        }

        if (!isValid) {
            return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
        }

        // TODO: Implement actual MQTT JSON preparation logic
        Json::Value mqttJson;
        mqttJson[_property] = value;
        return {zigbee::expose::CheckResultCode::OK, mqttJson};
    } catch (const std::exception& e) {
        WARN("Error checking enum value: %s", e.what());
        return {zigbee::expose::CheckResultCode::CODE_ERROR, Json::Value()};
    }
}

