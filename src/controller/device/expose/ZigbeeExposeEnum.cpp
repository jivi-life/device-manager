#include "controller/device/expose/ZigbeeExposeEnum.h"
#include "common/util/log.h"

ZigbeeExposeEnum::ZigbeeExposeEnum(int access, const std::string& description, const std::string& label,
                                   const std::string& name, const std::string& property,
                                   const std::vector<Json::Value>& values,
                                   const std::optional<std::string>& category,
                                   const std::optional<std::string>& endpoint)
    : ZigbeeExpose(access, description, label, name, property, zigbee::expose::Type::ENUM, category, endpoint),
      _values(values) {
}

std::shared_ptr<ZigbeeExposeEnum> ZigbeeExposeEnum::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string name = json.isMember("name") ? json["name"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        std::vector<Json::Value> values;
        if (json.isMember("values") && json["values"].isArray()) {
            for (const auto& value : json["values"]) {
                values.push_back(value);
            }
        }

        return std::make_shared<ZigbeeExposeEnum>(access, description, label, name, property, values, category, endpoint);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeEnum from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeEnum::toJson() const {
    Json::Value json;
    json["access"] = _access;
    json["description"] = _description;
    json["label"] = _label;
    json["name"] = _name;
    json["property"] = _property;
    json["type"] = "enum";

    if (_category.has_value()) {
        json["category"] = _category.value();
    }
    if (_endpoint.has_value()) {
        json["endpoint"] = _endpoint.value();
    }

    Json::Value valuesArray(Json::arrayValue);
    for (const auto& value : _values) {
        valuesArray.append(value);
    }
    json["values"] = valuesArray;

    return json;
}

zigbee::expose::CheckResultCode ZigbeeExposeEnum::checkValue(const Json::Value& value) const {
    try {
        if (_values.empty()) {
            return zigbee::expose::CheckResultCode::INVALID_VALUE;
        }

        if (value.isNumeric()) {
            int numValue = value.asInt();
            for (const auto& v : _values) {
                if (v.isNumeric() && v.asInt() == numValue) {
                    return zigbee::expose::CheckResultCode::OK;
                }
            }
        } else if (value.isString()) {
            std::string strValue = value.asString();
            for (const auto& v : _values) {
                if (v.isString() && v.asString() == strValue) {
                    return zigbee::expose::CheckResultCode::OK;
                }
            }
        }

        return zigbee::expose::CheckResultCode::INVALID_VALUE;
    } catch (const std::exception& e) {
        WARN("Error checking enum value: %s", e.what());
        return zigbee::expose::CheckResultCode::CODE_ERROR;
    }
}

