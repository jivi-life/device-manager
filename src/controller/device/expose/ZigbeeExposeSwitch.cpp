#include "controller/device/expose/ZigbeeExposeSwitch.h"
#include "controller/device/expose/ZigbeeExpose.h"
#include "common/util/log.h"

ZigbeeExposeSwitch::ZigbeeExposeSwitch(const std::string& description,
                                      const std::vector<std::shared_ptr<ZigbeeExpose>>& features,
                                      const std::optional<std::string>& endpoint)
    : ZigbeeExpose(0, description, "", "", "", zigbee::expose::Type::SWITCH, std::nullopt, endpoint),
      _features(features) {
}

std::shared_ptr<ZigbeeExposeSwitch> ZigbeeExposeSwitch::fromJson(const Json::Value& json) {
    try {
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        std::vector<std::shared_ptr<ZigbeeExpose>> features;
        if (json.isMember("features") && json["features"].isArray()) {
            for (const auto& featureJson : json["features"]) {
                auto feature = ZigbeeExpose::fromJson(featureJson);
                if (feature) {
                    features.push_back(feature);
                }
            }
        }

        return std::make_shared<ZigbeeExposeSwitch>(description, features, endpoint);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeSwitch from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeSwitch::toJson() const {
    Json::Value json;
    json["type"] = "switch";

    if (!_description.empty()) {
        json["description"] = _description;
    }
    if (_endpoint.has_value()) {
        json["endpoint"] = _endpoint.value();
    }

    Json::Value featuresArray(Json::arrayValue);
    for (const auto& feature : _features) {
        featuresArray.append(feature->toJson());
    }
    json["features"] = featuresArray;

    return json;
}

zigbee::expose::CheckResultCode ZigbeeExposeSwitch::checkValue(const Json::Value& value) const {
    // Switch는 features 내의 expose들을 재귀적으로 검사
    for (const auto& feature : _features) {
        if (feature->hasSetAccess()) {
            auto result = feature->checkValue(value);
            if (result == zigbee::expose::CheckResultCode::OK) {
                return result;
            }
        }
    }
    return zigbee::expose::CheckResultCode::INVALID_VALUE;
}

