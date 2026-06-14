#include "device/expose/ExposeParser.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace zigbee::expose {

jivi::model::Expose ParseExpose(const nlohmann::json& leafJson) {
    jivi::model::Expose e;
    e.type        = leafJson.value("type", std::string{});
    e.property    = leafJson.value("property", std::string{});
    e.label       = leafJson.value("label", std::string{});
    e.description = leafJson.value("description", std::string{});
    e.access      = leafJson.value("access", 0);

    // 나머지 모든 키를 verbatim 보존 (타입 손실 없음).
    nlohmann::json attrs = nlohmann::json::object();
    for (auto it = leafJson.begin(); it != leafJson.end(); ++it) {
        const std::string& key = it.key();
        if (key == "type" || key == "property" || key == "label" ||
            key == "description" || key == "access" || key == "endpoint")
            continue;
        attrs[key] = it.value();
    }
    e.attributes = std::move(attrs);
    return e;
}

namespace {

std::pair<CheckResultCode, nlohmann::json> Ok(const std::string& property, const nlohmann::json& v) {
    nlohmann::json o = nlohmann::json::object();
    o[property] = v;
    return {CheckResultCode::OK, o};
}

std::pair<CheckResultCode, nlohmann::json> Invalid() {
    return {CheckResultCode::INVALID_VALUE, nlohmann::json{}};
}

// 문자열 value를 expose 정식 값과 대소문자 무시로 비교한다.
// 문자열이 아니면 JSON 동등성으로 폴백하므로 기존 정확 일치 동작을 보존한다.
bool EqualsIgnoreCase(const nlohmann::json& a, const nlohmann::json& b) {
    if (!a.is_string() || !b.is_string()) return a == b;
    std::string sa = a.get<std::string>(), sb = b.get<std::string>();
    std::transform(sa.begin(), sa.end(), sa.begin(), ::tolower);
    std::transform(sb.begin(), sb.end(), sb.begin(), ::tolower);
    return sa == sb;
}

// composite feature의 식별자는 property 우선, 없으면 name.
std::string FeatureKey(const nlohmann::json& feature) {
    if (feature.contains("property") && feature["property"].is_string()) return feature["property"].get<std::string>();
    if (feature.contains("name") && feature["name"].is_string())         return feature["name"].get<std::string>();
    return {};
}

} // namespace

std::pair<CheckResultCode, nlohmann::json>
validateSetValue(const std::string& type,
                 const std::string& property,
                 const nlohmann::json& attributes,
                 const nlohmann::json& value) {
    if (type == "numeric") {
        if (!value.is_number()) return Invalid();
        double v = value.get<double>();
        if (attributes.contains("value_min") && attributes["value_min"].is_number() &&
            v < attributes["value_min"].get<double>()) return Invalid();
        if (attributes.contains("value_max") && attributes["value_max"].is_number() &&
            v > attributes["value_max"].get<double>()) return Invalid();
        if (attributes.contains("value_step") && attributes["value_step"].is_number()) {
            double step = attributes["value_step"].get<double>();
            if (step > 0.0) {
                double r = std::fmod(v, step);
                double eps = step * 1e-6;
                if (r > eps && std::fabs(r - step) > eps) return Invalid();
            }
        }
        return Ok(property, value);
    }
    if (type == "binary") {
        // boolean 입력(true/false)은 expose의 on/off 정식 값으로 매핑한다.
        if (value.is_boolean()) {
            const char* key = value.get<bool>() ? "value_on" : "value_off";
            if (attributes.contains(key)) return Ok(property, attributes[key]);
            return Invalid();
        }
        // 문자열 입력은 대소문자 무시 비교 후 expose의 정식 값으로 정규화한다("on" -> "ON").
        for (const char* key : {"value_on", "value_off", "value_toggle"}) {
            if (attributes.contains(key) && EqualsIgnoreCase(value, attributes[key]))
                return Ok(property, attributes[key]);
        }
        return Invalid();
    }
    if (type == "enum") {
        if (attributes.contains("values") && attributes["values"].is_array()) {
            for (const auto& v : attributes["values"]) if (EqualsIgnoreCase(v, value)) return Ok(property, v);
        }
        return Invalid();
    }
    if (type == "text") {
        if (!value.is_string()) return Invalid();
        return Ok(property, value);
    }
    if (type == "list") {
        if (!value.is_array()) return Invalid();
        return Ok(property, value);
    }
    if (type == "composite") {
        if (!value.is_object()) return Invalid();
        // features 정보가 없으면 객체를 그대로 통과시킨다.
        if (!attributes.contains("features") || !attributes["features"].is_array())
            return Ok(property, value);

        nlohmann::json composed = nlohmann::json::object();
        for (auto it = value.begin(); it != value.end(); ++it) {
            const std::string& key = it.key();
            const nlohmann::json* feat = nullptr;
            for (const auto& f : attributes["features"]) {
                if (FeatureKey(f) == key) { feat = &f; break; }
            }
            if (!feat) return {CheckResultCode::INVALID_KEY, nlohmann::json{}};
            std::string ft = feat->value("type", std::string{});
            // feature 객체 자체가 그 feature의 속성 맵 역할을 한다.
            auto [rc, sub] = validateSetValue(ft, key, *feat, it.value());
            if (rc != CheckResultCode::OK) return {rc, nlohmann::json{}};
            composed[key] = sub.at(key);
        }
        return Ok(property, composed);
    }
    return {CheckResultCode::NOT_SUPPORTED_FEATURE_TYPE, nlohmann::json{}};
}

} // namespace zigbee::expose
