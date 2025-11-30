#pragma once

#include "controller/device/expose/ZigbeeExpose.h"
#include <vector>
#include <memory>

class ZigbeeExposeLock : public ZigbeeExpose {
public:
    ZigbeeExposeLock(const std::string& description,
                     const std::vector<std::shared_ptr<ZigbeeExpose>>& features,
                     const std::optional<std::string>& endpoint = std::nullopt);

    static std::shared_ptr<ZigbeeExposeLock> fromJson(const Json::Value& json);

    Json::Value toJson() const override;
    zigbee::expose::CheckResultCode checkValue(const Json::Value& value) const override;

    const std::vector<std::shared_ptr<ZigbeeExpose>>& getFeatures() const { return _features; }

private:
    std::vector<std::shared_ptr<ZigbeeExpose>> _features;
};

