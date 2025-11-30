#include "controller/device/expose/ZigbeeExposeBinary.h"
#include "common/util/log.h"
#include <algorithm>
#include <cctype>

ZigbeeExposeBinary::ZigbeeExposeBinary(int access, const std::string& description, const std::string& label,
                                       const std::string& name, const std::string& property,
                                       const std::optional<std::string>& category,
                                       const std::optional<std::string>& endpoint,
                                       const Json::Value& valueOn,
                                       const Json::Value& valueOff,
                                       const std::optional<std::string>& valueToggle)
    : ZigbeeExpose(access, description, label, name, property, zigbee::expose::Type::BINARY, category, endpoint),
      _valueOn(valueOn), _valueOff(valueOff), _valueToggle(valueToggle) {
}

std::shared_ptr<ZigbeeExposeBinary> ZigbeeExposeBinary::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string name = json.isMember("name") ? json["name"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        Json::Value valueOn = json.isMember("value_on") ? json["value_on"] : Json::Value();
        Json::Value valueOff = json.isMember("value_off") ? json["value_off"] : Json::Value();
        std::optional<std::string> valueToggle = json.isMember("value_toggle") ? std::make_optional(json["value_toggle"].asString()) : std::nullopt;

        return std::make_shared<ZigbeeExposeBinary>(access, description, label, name, property,
                                                    category, endpoint, valueOn, valueOff, valueToggle);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeBinary from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeBinary::toJson() const {
    Json::Value json;
    json["access"] = _access;
    json["description"] = _description;
    json["label"] = _label;
    json["name"] = _name;
    json["property"] = _property;
    json["type"] = "binary";

    if (_category.has_value()) {
        json["category"] = _category.value();
    }
    if (_endpoint.has_value()) {
        json["endpoint"] = _endpoint.value();
    }
    if (!_valueOn.isNull()) {
        json["value_on"] = _valueOn;
    }
    if (!_valueOff.isNull()) {
        json["value_off"] = _valueOff;
    }
    if (_valueToggle.has_value()) {
        json["value_toggle"] = _valueToggle.value();
    }

    return json;
}

zigbee::expose::CheckResultCode ZigbeeExposeBinary::checkValue(const Json::Value& value) const {
    try {
        // 입력값을 소문자로 변환
        std::string lowerValue = value.asString();
        std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);

        // value_on 확인
        if (!_valueOn.isNull()) {
            std::string temp = _valueOn.asString();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                return zigbee::expose::CheckResultCode::OK;
            }
        }

        // value_off 확인
        if (!_valueOff.isNull()) {
            std::string temp = _valueOff.asString();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                return zigbee::expose::CheckResultCode::OK;
            }
        }

        // value_toggle 확인
        if (_valueToggle.has_value()) {
            std::string temp = _valueToggle.value();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                return zigbee::expose::CheckResultCode::OK;
            }
        }

        return zigbee::expose::CheckResultCode::INVALID_VALUE;
    } catch (const std::exception& e) {
        WARN("Error checking binary value: %s", e.what());
        return zigbee::expose::CheckResultCode::CODE_ERROR;
    }
}

