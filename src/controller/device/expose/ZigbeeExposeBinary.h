#pragma once

#include "controller/device/expose/ZigbeeExpose.h"

class ZigbeeExposeBinary : public ZigbeeExpose {
public:
    ZigbeeExposeBinary(int access, const std::string& description, const std::string& label,
                       const std::string& property,
                       const std::optional<std::string>& category = std::nullopt,
                       const std::optional<std::string>& endpoint = std::nullopt,
                       const Json::Value& valueOn = Json::Value(),
                       const Json::Value& valueOff = Json::Value(),
                       const std::optional<std::string>& valueToggle = std::nullopt);

    static std::shared_ptr<ZigbeeExposeBinary> fromJson(const Json::Value& json);

    dm_client::ExposeInfoDBus toExposeInfo() const override;
    std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const override;

private:
    Json::Value _valueOn;
    Json::Value _valueOff;
    std::optional<std::string> _valueToggle;
};
