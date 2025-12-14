#pragma once

#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <utility>
#include <json/json.h>
#include "controller/device/expose/zigbee_expose_defs.h"

// Forward declarations
class ZigbeeExposeNumeric;
class ZigbeeExposeBinary;
class ZigbeeExposeEnum;
class ZigbeeExposeComposite;
class ZigbeeExposeList;
class ZigbeeExposeText;

class ZigbeeExpose {
public:
    virtual ~ZigbeeExpose() = default;

    // Factory method to create expose from JSON
    static std::shared_ptr<ZigbeeExpose> fromJson(const Json::Value& json);

    // Serialize to JSON (for DBus deviceinfo exposure)
    virtual Json::Value toJson() const = 0;

    // Validate value and prepare MQTT JSON
    // Returns: pair<CheckResultCode, Json::Value for MQTT request>
    // On success: {OK, {"property": value}}
    // On failure: {ErrorCode, {}}
    virtual std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const = 0;

    // Check if has SET access
    bool hasSetAccess() const;

    // Label getter (needed for map key lookup in ZigbeeDevice)
    const std::string& getLabel() const { return _label; }
    // Property getter (needed for fallback lookup)
    const std::string& getProperty() const { return _property; }
    // Type getter (needed for type checking)
    zigbee::expose::Type getType() const { return _type; }

protected:
    ZigbeeExpose(int access, const std::string& description, const std::string& label,
                  const std::string& property, zigbee::expose::Type type,
                  const std::optional<std::string>& category = std::nullopt,
                  const std::optional<std::string>& endpoint = std::nullopt);

    int _access;
    std::string _description;
    std::string _label;
    std::string _property;
    zigbee::expose::Type _type;
    std::optional<std::string> _category;
    std::optional<std::string> _endpoint;
    Json::Value _value;  // Current value storage
};
