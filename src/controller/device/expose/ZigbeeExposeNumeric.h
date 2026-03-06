#pragma once

#include "controller/device/expose/ZigbeeExpose.h"
#include <vector>

namespace zigbee {
    namespace expose {
        struct Preset;
    }
}

class ZigbeeExposeNumeric : public ZigbeeExpose {
public:
    ZigbeeExposeNumeric(int access, const std::string& description, const std::string& label,
                        const std::string& property,
                        const std::optional<std::string>& category = std::nullopt,
                        const std::optional<std::string>& endpoint = std::nullopt,
                        const std::optional<int>& valueMin = std::nullopt,
                        const std::optional<int>& valueMax = std::nullopt,
                        const std::optional<int>& valueStep = std::nullopt,
                        const std::optional<std::string>& unit = std::nullopt,
                        const std::vector<zigbee::expose::Preset>& presets = {});

    static std::shared_ptr<ZigbeeExposeNumeric> fromJson(const Json::Value& json);

    dm_client::ExposeInfoDBus toExposeInfo() const override;
    std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const override;

private:
    std::optional<int> _valueMin;
    std::optional<int> _valueMax;
    std::optional<int> _valueStep;
    std::optional<std::string> _unit;
    std::vector<zigbee::expose::Preset> _presets;
};
