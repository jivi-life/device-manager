#pragma once

#include "controller/device/expose/ZigbeeExpose.h"
#include <vector>
#include <memory>

class ZigbeeExposeComposite : public ZigbeeExpose {
public:
    ZigbeeExposeComposite(int access, const std::string& description, const std::string& label,
                          const std::string& property,
                          const std::vector<std::shared_ptr<ZigbeeExpose>>& features,
                          const std::optional<std::string>& category = std::nullopt,
                          const std::optional<std::string>& endpoint = std::nullopt);

    static std::shared_ptr<ZigbeeExposeComposite> fromJson(const Json::Value& json);

    dm_client::ExposeInfoDBus toExposeInfo() const override;
    std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const override;

    const std::vector<std::shared_ptr<ZigbeeExpose>>& getFeatures() const { return _features; }

private:
    std::vector<std::shared_ptr<ZigbeeExpose>> _features;
};
