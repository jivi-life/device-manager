#pragma once

#include "controller/device/expose/ZigbeeExpose.h"
#include <vector>
#include <memory>
#include <map>
#include <string>
#include <json/json.h>

namespace zigbee {
    namespace expose {
        std::shared_ptr<ZigbeeExpose> findExposeByProperty(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes,
            const std::string& property);

        std::map<std::string, std::vector<std::shared_ptr<ZigbeeExpose>>> getExposesByEndpoint(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes);

        std::vector<std::shared_ptr<ZigbeeExpose>> getExposesForEndpoint(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes,
            const std::string& endpoint);

        CheckResultCode checkExposeKeyValue(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes,
            const std::string& key,
            const Json::Value& value);
    }
}

