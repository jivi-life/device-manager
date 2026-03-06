#pragma once

#include "controller/device/expose/ZigbeeExpose.h"
#include <vector>

class ZigbeeExposeList : public ZigbeeExpose {
public:
    ZigbeeExposeList(int access, const std::string& description, const std::string& label,
                     const std::string& property,
                     const std::string& itemType,
                     const std::optional<std::string>& category = std::nullopt,
                     const std::optional<std::string>& endpoint = std::nullopt,
                     const std::vector<Json::Value>& itemValues = {});

    static std::shared_ptr<ZigbeeExposeList> fromJson(const Json::Value& json);

    dm_client::ExposeInfoDBus toExposeInfo() const override;
    std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const override;

private:
    std::string _itemType;
    std::vector<Json::Value> _itemValues;
};
