#pragma once

#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <json/json.h>
#include "controller/device/expose/zigbee_expose_defs.h"

// Forward declarations
class ZigbeeExposeNumeric;
class ZigbeeExposeBinary;
class ZigbeeExposeEnum;
class ZigbeeExposeComposite;
class ZigbeeExposeList;
class ZigbeeExposeText;
class ZigbeeExposeSwitch;
class ZigbeeExposeLock;
class ZigbeeExposeLight;
class ZigbeeExposeCover;
class ZigbeeExposeFan;
class ZigbeeExposeClimate;

class ZigbeeExpose {
public:
    virtual ~ZigbeeExpose() = default;

    // Factory method to create expose from JSON
    static std::shared_ptr<ZigbeeExpose> fromJson(const Json::Value& json);

    // Serialize to JSON
    virtual Json::Value toJson() const = 0;

    // Validate value
    virtual zigbee::expose::CheckResultCode checkValue(const Json::Value& value) const = 0;

    // Check if has SET access
    bool hasSetAccess() const;

    // Getters
    int getAccess() const { return _access; }
    const std::string& getDescription() const { return _description; }
    const std::string& getLabel() const { return _label; }
    const std::string& getName() const { return _name; }
    const std::string& getProperty() const { return _property; }
    zigbee::expose::Type getType() const { return _type; }
    const std::optional<std::string>& getCategory() const { return _category; }
    const std::optional<std::string>& getEndpointName() const { return _endpoint; }

protected:
    ZigbeeExpose(int access, const std::string& description, const std::string& label,
                  const std::string& name, const std::string& property, zigbee::expose::Type type,
                  const std::optional<std::string>& category = std::nullopt,
                  const std::optional<std::string>& endpoint = std::nullopt);

    int _access;
    std::string _description;
    std::string _label;
    std::string _name;
    std::string _property;
    zigbee::expose::Type _type;
    std::optional<std::string> _category;
    std::optional<std::string> _endpoint;
};
