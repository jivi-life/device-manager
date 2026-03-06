#pragma once

#include "controller/device/expose/ZigbeeExpose.h"

class ZigbeeExposeText : public ZigbeeExpose {
public:
    ZigbeeExposeText(int access, const std::string& description, const std::string& label,
                     const std::string& property,
                     const std::optional<std::string>& category = std::nullopt,
                     const std::optional<std::string>& endpoint = std::nullopt);

    static std::shared_ptr<ZigbeeExposeText> fromJson(const Json::Value& json);

    dm_client::ExposeInfoDBus toExposeInfo() const override;
    std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const override;
};
