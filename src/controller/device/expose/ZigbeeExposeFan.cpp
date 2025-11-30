#include "controller/device/expose/ZigbeeExposeFan.h"
#include "controller/device/expose/ZigbeeExpose.h"
#include "common/util/log.h"

ZigbeeExposeFan::ZigbeeExposeFan(const std::string& description,
                                const std::vector<std::shared_ptr<ZigbeeExpose>>& features,
                                const std::optional<std::string>& endpoint)
    : ZigbeeExpose(0, description, "", "", "", zigbee::expose::Type::FAN, std::nullopt, endpoint),
      _features(features) {
}

std::shared_ptr<ZigbeeExposeFan> ZigbeeExposeFan::fromJson(const Json::Value& json) {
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

        return std::make_shared<ZigbeeExposeFan>(description, features, endpoint);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeFan from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeFan::toJson() const {
    Json::Value json;
    json["type"] = "fan";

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

zigbee::expose::CheckResultCode ZigbeeExposeFan::checkValue(const Json::Value& value) const {
    // Fan은 features 내의 expose들을 재귀적으로 검사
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

