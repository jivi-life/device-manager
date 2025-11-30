#include "controller/device/expose/ZigbeeExposeComposite.h"
#include "common/util/log.h"

ZigbeeExposeComposite::ZigbeeExposeComposite(int access, const std::string& description, const std::string& label,
                                             const std::string& name, const std::string& property,
                                             const std::vector<std::shared_ptr<ZigbeeExpose>>& features,
                                             const std::optional<std::string>& category,
                                             const std::optional<std::string>& endpoint)
    : ZigbeeExpose(access, description, label, name, property, zigbee::expose::Type::COMPOSITE, category, endpoint),
      _features(features) {
}

std::shared_ptr<ZigbeeExposeComposite> ZigbeeExposeComposite::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string name = json.isMember("name") ? json["name"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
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

        return std::make_shared<ZigbeeExposeComposite>(access, description, label, name, property, features, category, endpoint);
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
    json["name"] = _name;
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

zigbee::expose::CheckResultCode ZigbeeExposeComposite::checkValue(const Json::Value& value) const {
    // TODO: Composite validation logic
    (void)value;
    return zigbee::expose::CheckResultCode::OK;
}

