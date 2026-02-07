#include "controller/device/expose/ZigbeeExposeComposite.h"
#include "controller/device/expose/ZigbeeExposeNumeric.h"
#include "controller/device/expose/ZigbeeExposeBinary.h"
#include "controller/device/expose/ZigbeeExposeEnum.h"
#include "controller/device/expose/ZigbeeExposeList.h"
#include "controller/device/expose/ZigbeeExposeText.h"
#include "shared_core/util/log.h"

ZigbeeExposeComposite::ZigbeeExposeComposite(int access, const std::string& description, const std::string& label,
                                             const std::string& property,
                                             const std::vector<std::shared_ptr<ZigbeeExpose>>& features,
                                             const std::optional<std::string>& category,
                                             const std::optional<std::string>& endpoint)
    : ZigbeeExpose(access, description, label, property, zigbee::expose::Type::COMPOSITE, category, endpoint),
      _features(features) {
}

std::shared_ptr<ZigbeeExposeComposite> ZigbeeExposeComposite::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        std::vector<std::shared_ptr<ZigbeeExpose>> features;
        if (json.isMember("features") && json["features"].isArray()) {
            for (const auto& featureJson : json["features"]) {
                std::string featureType = featureJson.isMember("type") ? featureJson["type"].asString() : "";
                
                // Composite 안에 composite는 허용하지 않음
                if (featureType == "composite") {
                    WARN("Composite inside composite is not allowed, skipping");
                    continue;
                }
                
                // 허용되는 타입: binary, numeric, enum, list, text
                std::shared_ptr<ZigbeeExpose> feature = nullptr;
                if (featureType == "numeric") {
                    feature = ZigbeeExposeNumeric::fromJson(featureJson);
                } else if (featureType == "binary") {
                    feature = ZigbeeExposeBinary::fromJson(featureJson);
                } else if (featureType == "enum") {
                    feature = ZigbeeExposeEnum::fromJson(featureJson);
                } else if (featureType == "list") {
                    feature = ZigbeeExposeList::fromJson(featureJson);
                } else if (featureType == "text") {
                    feature = ZigbeeExposeText::fromJson(featureJson);
                } else {
                    WARN("Unknown or unsupported feature type in composite: %s", featureType.c_str());
                    continue;
                }
                
                if (feature) {
                    features.push_back(feature);
                }
            }
        }

        return std::make_shared<ZigbeeExposeComposite>(access, description, label, property, features, category, endpoint);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeComposite from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeComposite::toJson() const {
    Json::Value json;
    json["access"] = _access;
    json["description"] = _description;
    json["label"] = _label;
    json["property"] = _property;
    json["type"] = "composite";

    if (_category.has_value()) {
        json["category"] = _category.value();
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

std::pair<zigbee::expose::CheckResultCode, Json::Value> ZigbeeExposeComposite::validateAndPrepareMqttJson(const Json::Value& value) const {
    // TODO: Implement Composite validation logic
    // Composite는 여러 feature의 값을 포함하는 객체로 예상됨
    if (!value.isObject()) {
        return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
    }
    
    Json::Value mqttJson;
    mqttJson[_property] = value;
    return {zigbee::expose::CheckResultCode::OK, mqttJson};
}
