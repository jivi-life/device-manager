#include "controller/device/expose/ZigbeeExposeNumeric.h"
#include "shared_core/common/util/log.h"
#include <algorithm>
#include <cctype>

ZigbeeExposeNumeric::ZigbeeExposeNumeric(int access, const std::string& description, const std::string& label,
                                         const std::string& property,
                                         const std::optional<std::string>& category,
                                         const std::optional<std::string>& endpoint,
                                         const std::optional<int>& valueMin,
                                         const std::optional<int>& valueMax,
                                         const std::optional<int>& valueStep,
                                         const std::optional<std::string>& unit,
                                         const std::vector<zigbee::expose::Preset>& presets)
    : ZigbeeExpose(access, description, label, property, zigbee::expose::Type::NUMERIC, category, endpoint),
      _valueMin(valueMin), _valueMax(valueMax), _valueStep(valueStep), _unit(unit), _presets(presets) {
}

std::shared_ptr<ZigbeeExposeNumeric> ZigbeeExposeNumeric::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        std::optional<int> valueMin = json.isMember("value_min") ? std::make_optional(json["value_min"].asInt()) : std::nullopt;
        std::optional<int> valueMax = json.isMember("value_max") ? std::make_optional(json["value_max"].asInt()) : std::nullopt;
        std::optional<int> valueStep = json.isMember("value_step") ? std::make_optional(json["value_step"].asInt()) : std::nullopt;
        std::optional<std::string> unit = json.isMember("unit") ? std::make_optional(json["unit"].asString()) : std::nullopt;

        std::vector<zigbee::expose::Preset> presets;
        if (json.isMember("presets") && json["presets"].isArray()) {
            for (const auto& presetJson : json["presets"]) {
                zigbee::expose::Preset preset;
                preset.description = presetJson.isMember("description") ? presetJson["description"].asString() : "";
                preset.name = presetJson.isMember("name") ? presetJson["name"].asString() : "";
                preset.value = presetJson.isMember("value") ? presetJson["value"].asInt() : 0;
                presets.push_back(preset);
            }
        }

        return std::make_shared<ZigbeeExposeNumeric>(access, description, label, property,
                                                      category, endpoint, valueMin, valueMax, valueStep, unit, presets);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeNumeric from JSON: %s", e.what());
        return nullptr;
    }
}

dm_client::ExposeInfoDBus ZigbeeExposeNumeric::toExposeInfo() const {
    std::map<std::string, sdbus::Variant> attrs;
    if (_valueMin.has_value())  attrs["value_min"]  = sdbus::Variant(static_cast<int32_t>(_valueMin.value()));
    if (_valueMax.has_value())  attrs["value_max"]  = sdbus::Variant(static_cast<int32_t>(_valueMax.value()));
    if (_valueStep.has_value()) attrs["value_step"] = sdbus::Variant(static_cast<int32_t>(_valueStep.value()));
    if (_unit.has_value())      attrs["unit"]       = sdbus::Variant(_unit.value());
    if (_category.has_value())  attrs["category"]   = sdbus::Variant(_category.value());
    if (_endpoint.has_value())  attrs["endpoint"]   = sdbus::Variant(_endpoint.value());

    return dm_client::ExposeInfoDBus{typeToString(), _property, _label, _description, _access, std::move(attrs)};
}

std::pair<zigbee::expose::CheckResultCode, Json::Value> ZigbeeExposeNumeric::validateAndPrepareMqttJson(const Json::Value& value) const {
    try {
        if (!value.isNumeric()) {
            return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
        }

        int valueInt = value.asInt();
        if (_valueMin.has_value() && valueInt < _valueMin.value()) {
            return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
        }
        if (_valueMax.has_value() && valueInt > _valueMax.value()) {
            return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
        }
        if (_valueStep.has_value() && valueInt % _valueStep.value() != 0) {
            return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
        }

        // TODO: Implement actual MQTT JSON preparation logic
        Json::Value mqttJson;
        mqttJson[_property] = value;
        return {zigbee::expose::CheckResultCode::OK, mqttJson};
    } catch (const std::exception& e) {
        WARN("Error checking numeric value: %s", e.what());
        return {zigbee::expose::CheckResultCode::CODE_ERROR, Json::Value()};
    }
}
