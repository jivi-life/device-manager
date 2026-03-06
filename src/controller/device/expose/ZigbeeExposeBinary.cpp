#include "controller/device/expose/ZigbeeExposeBinary.h"
#include "shared_core/common/util/log.h"
#include <algorithm>
#include <cctype>

ZigbeeExposeBinary::ZigbeeExposeBinary(int access, const std::string& description, const std::string& label,
                                       const std::string& property,
                                       const std::optional<std::string>& category,
                                       const std::optional<std::string>& endpoint,
                                       const Json::Value& valueOn,
                                       const Json::Value& valueOff,
                                       const std::optional<std::string>& valueToggle)
    : ZigbeeExpose(access, description, label, property, zigbee::expose::Type::BINARY, category, endpoint),
      _valueOn(valueOn), _valueOff(valueOff), _valueToggle(valueToggle) {
}

std::shared_ptr<ZigbeeExposeBinary> ZigbeeExposeBinary::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        Json::Value valueOn = json.isMember("value_on") ? json["value_on"] : Json::Value();
        Json::Value valueOff = json.isMember("value_off") ? json["value_off"] : Json::Value();
        std::optional<std::string> valueToggle = json.isMember("value_toggle") ? std::make_optional(json["value_toggle"].asString()) : std::nullopt;

        return std::make_shared<ZigbeeExposeBinary>(access, description, label, property,
                                                    category, endpoint, valueOn, valueOff, valueToggle);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeBinary from JSON: %s", e.what());
        return nullptr;
    }
}

dm_client::ExposeInfoDBus ZigbeeExposeBinary::toExposeInfo() const {
    std::map<std::string, sdbus::Variant> attrs;
    if (!_valueOn.isNull())        attrs["value_on"]     = sdbus::Variant(_valueOn.asString());
    if (!_valueOff.isNull())       attrs["value_off"]    = sdbus::Variant(_valueOff.asString());
    if (_valueToggle.has_value())  attrs["value_toggle"] = sdbus::Variant(_valueToggle.value());
    if (_category.has_value())     attrs["category"]     = sdbus::Variant(_category.value());
    if (_endpoint.has_value())     attrs["endpoint"]     = sdbus::Variant(_endpoint.value());

    return dm_client::ExposeInfoDBus{typeToString(), _property, _label, _description, _access, std::move(attrs)};
}

std::pair<zigbee::expose::CheckResultCode, Json::Value> ZigbeeExposeBinary::validateAndPrepareMqttJson(const Json::Value& value) const {
    try {
        // 입력값을 소문자로 변환
        std::string lowerValue = value.asString();
        std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);

        bool isValid = false;

        // value_on 확인
        if (!_valueOn.isNull()) {
            std::string temp = _valueOn.asString();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                isValid = true;
            }
        }

        // value_off 확인
        if (!isValid && !_valueOff.isNull()) {
            std::string temp = _valueOff.asString();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                isValid = true;
            }
        }

        // value_toggle 확인
        if (!isValid && _valueToggle.has_value()) {
            std::string temp = _valueToggle.value();
            std::transform(temp.begin(), temp.end(), temp.begin(), ::tolower);
            if (lowerValue == temp) {
                isValid = true;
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
        WARN("Error checking binary value: %s", e.what());
        return {zigbee::expose::CheckResultCode::CODE_ERROR, Json::Value()};
    }
}

