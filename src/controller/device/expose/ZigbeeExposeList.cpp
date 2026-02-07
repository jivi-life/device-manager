#include "controller/device/expose/ZigbeeExposeList.h"
#include "shared_core/util/log.h"

ZigbeeExposeList::ZigbeeExposeList(int access, const std::string& description, const std::string& label,
                                   const std::string& property,
                                   const std::string& itemType,
                                   const std::optional<std::string>& category,
                                   const std::optional<std::string>& endpoint,
                                   const std::vector<Json::Value>& itemValues)
    : ZigbeeExpose(access, description, label, property, zigbee::expose::Type::LIST, category, endpoint),
      _itemType(itemType), _itemValues(itemValues) {
}

std::shared_ptr<ZigbeeExposeList> ZigbeeExposeList::fromJson(const Json::Value& json) {
    try {
        int access = json.isMember("access") ? json["access"].asInt() : 0;
        std::string description = json.isMember("description") ? json["description"].asString() : "";
        std::string label = json.isMember("label") ? json["label"].asString() : "";
        std::string property = json.isMember("property") ? json["property"].asString() : "";
        std::optional<std::string> category = json.isMember("category") ? std::make_optional(json["category"].asString()) : std::nullopt;
        std::optional<std::string> endpoint = json.isMember("endpoint") ? std::make_optional(json["endpoint"].asString()) : std::nullopt;

        std::string itemType = json.isMember("item_type") ? json["item_type"].asString() : "";

        std::vector<Json::Value> itemValues;
        if (json.isMember("item_values") && json["item_values"].isArray()) {
            for (const auto& itemValue : json["item_values"]) {
                itemValues.push_back(itemValue);
            }
        }

        return std::make_shared<ZigbeeExposeList>(access, description, label, property, itemType, category, endpoint, itemValues);
    } catch (const std::exception& e) {
        WARN("Error parsing ZigbeeExposeList from JSON: %s", e.what());
        return nullptr;
    }
}

Json::Value ZigbeeExposeList::toJson() const {
    Json::Value json;
    json["access"] = _access;
    json["description"] = _description;
    json["label"] = _label;
    json["property"] = _property;
    json["type"] = "list";

    if (_category.has_value()) {
        json["category"] = _category.value();
    }
    if (_endpoint.has_value()) {
        json["endpoint"] = _endpoint.value();
    }
    if (!_itemType.empty()) {
        json["item_type"] = _itemType;
    }
    if (!_itemValues.empty()) {
        Json::Value itemValuesArray(Json::arrayValue);
        for (const auto& itemValue : _itemValues) {
            itemValuesArray.append(itemValue);
        }
        json["item_values"] = itemValuesArray;
    }

    return json;
}

std::pair<zigbee::expose::CheckResultCode, Json::Value> ZigbeeExposeList::validateAndPrepareMqttJson(const Json::Value& value) const {
    // TODO: Implement List validation logic
    if (!value.isArray()) {
        return {zigbee::expose::CheckResultCode::INVALID_VALUE, Json::Value()};
    }
    
    Json::Value mqttJson;
    mqttJson[_property] = value;
    return {zigbee::expose::CheckResultCode::OK, mqttJson};
}
