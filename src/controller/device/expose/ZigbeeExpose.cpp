#include "controller/device/expose/ZigbeeExpose.h"
#include "controller/device/expose/ZigbeeExposeNumeric.h"
#include "controller/device/expose/ZigbeeExposeBinary.h"
#include "controller/device/expose/ZigbeeExposeEnum.h"
#include "controller/device/expose/ZigbeeExposeComposite.h"
#include "controller/device/expose/ZigbeeExposeList.h"
#include "controller/device/expose/ZigbeeExposeText.h"
#include "controller/device/expose/ZigbeeExposeSwitch.h"
#include "controller/device/expose/ZigbeeExposeLock.h"
#include "controller/device/expose/ZigbeeExposeLight.h"
#include "controller/device/expose/ZigbeeExposeCover.h"
#include "controller/device/expose/ZigbeeExposeFan.h"
#include "controller/device/expose/ZigbeeExposeClimate.h"
#include "common/util/log.h"

ZigbeeExpose::ZigbeeExpose(int access, const std::string& description, const std::string& label,
                            const std::string& name, const std::string& property, zigbee::expose::Type type,
                            const std::optional<std::string>& category,
                            const std::optional<std::string>& endpoint)
    : _access(access), _description(description), _label(label), _name(name), _property(property),
      _type(type), _category(category), _endpoint(endpoint) {
}

bool ZigbeeExpose::hasSetAccess() const {
    return (_access & zigbee::expose::ACCESS_SET) == zigbee::expose::ACCESS_SET;
}

std::shared_ptr<ZigbeeExpose> ZigbeeExpose::fromJson(const Json::Value& json) {
    if (json.isNull() || json.empty()) {
        return nullptr;
    }

    try {
        std::string typeStr = json["type"].asString();

        if (typeStr == "numeric") {
            return ZigbeeExposeNumeric::fromJson(json);
        } else if (typeStr == "binary") {
            return ZigbeeExposeBinary::fromJson(json);
        } else if (typeStr == "enum") {
            return ZigbeeExposeEnum::fromJson(json);
        } else if (typeStr == "composite") {
            return ZigbeeExposeComposite::fromJson(json);
        } else if (typeStr == "list") {
            return ZigbeeExposeList::fromJson(json);
        } else if (typeStr == "text") {
            return ZigbeeExposeText::fromJson(json);
        } else if (typeStr == "switch") {
            return ZigbeeExposeSwitch::fromJson(json);
        } else if (typeStr == "lock") {
            return ZigbeeExposeLock::fromJson(json);
        } else if (typeStr == "light") {
            return ZigbeeExposeLight::fromJson(json);
        } else if (typeStr == "cover") {
            return ZigbeeExposeCover::fromJson(json);
        } else if (typeStr == "fan") {
            return ZigbeeExposeFan::fromJson(json);
        } else if (typeStr == "climate") {
            return ZigbeeExposeClimate::fromJson(json);
        } else {
            WARN("Unknown expose type: %s", typeStr.c_str());
            return nullptr;
        }
    } catch (const std::exception& e) {
        WARN("Error parsing expose JSON: %s", e.what());
        return nullptr;
    }
}

