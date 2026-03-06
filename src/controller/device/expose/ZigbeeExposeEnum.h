#pragma once

#include "controller/device/expose/ZigbeeExpose.h"
#include <vector>

class ZigbeeExposeEnum : public ZigbeeExpose {
public:
    ZigbeeExposeEnum(int access, const std::string& description, const std::string& label,
                     const std::string& property,
                     const std::vector<Json::Value>& values,
                     const std::optional<std::string>& category = std::nullopt,
                     const std::optional<std::string>& endpoint = std::nullopt);

    static std::shared_ptr<ZigbeeExposeEnum> fromJson(const Json::Value& json);

    dm_client::ExposeInfoDBus toExposeInfo() const override;
    std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const override;

private:
    std::vector<Json::Value> _values;
};
