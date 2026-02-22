#pragma once

#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <utility>
#include <json/json.h>
#include <sdbus-c++/sdbus-c++.h>
#include "controller/device/expose/zigbee_expose_defs.h"
#include "shared_core/common/client/devicemanager/dm_types.h"

// Forward declarations
class ZigbeeExposeNumeric;
class ZigbeeExposeBinary;
class ZigbeeExposeEnum;
class ZigbeeExposeComposite;
class ZigbeeExposeList;
class ZigbeeExposeText;

using ExposeInfoDBus = sdbus::Struct<
    std::string,                                    // type
    std::string,                                    // property
    std::string,                                    // label
    std::string,                                    // description
    int32_t,                                        // access
    std::map<std::string, sdbus::Variant>           // attributes
>;

class ZigbeeExpose {
public:
    virtual ~ZigbeeExpose() = default;

    static std::shared_ptr<ZigbeeExpose> fromJson(const Json::Value& json);

    virtual ExposeInfoDBus toExposeInfo() const = 0;

    virtual std::pair<zigbee::expose::CheckResultCode, Json::Value> validateAndPrepareMqttJson(const Json::Value& value) const = 0;

    bool hasSetAccess() const;

    const std::string& getLabel() const { return _label; }
    const std::string& getProperty() const { return _property; }
    zigbee::expose::Type getType() const { return _type; }

protected:
    ZigbeeExpose(int access, const std::string& description, const std::string& label,
                  const std::string& property, zigbee::expose::Type type,
                  const std::optional<std::string>& category = std::nullopt,
                  const std::optional<std::string>& endpoint = std::nullopt);

    std::string typeToString() const;

    int _access;
    std::string _description;
    std::string _label;
    std::string _property;
    zigbee::expose::Type _type;
    std::optional<std::string> _category;
    std::optional<std::string> _endpoint;
    Json::Value _value;
};
