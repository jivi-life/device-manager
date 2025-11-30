#include "controller/device/expose/ZigbeeExposeUtils.h"
#include "controller/device/expose/ZigbeeExposeComposite.h"
#include "controller/device/expose/ZigbeeExposeSwitch.h"
#include "controller/device/expose/ZigbeeExposeLock.h"
#include "controller/device/expose/ZigbeeExposeLight.h"
#include "controller/device/expose/ZigbeeExposeCover.h"
#include "controller/device/expose/ZigbeeExposeFan.h"
#include "controller/device/expose/ZigbeeExposeClimate.h"
#include "common/util/log.h"

namespace zigbee {
    namespace expose {
        std::shared_ptr<ZigbeeExpose> findExposeByProperty(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes,
            const std::string& property) {
            for (const auto& expose : exposes) {
                if (expose->getProperty() == property) {
                    return expose;
                }

                // Check features for composite and role types
                auto composite = std::dynamic_pointer_cast<ZigbeeExposeComposite>(expose);
                if (composite) {
                    auto found = findExposeByProperty(composite->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }

                auto switchExpose = std::dynamic_pointer_cast<ZigbeeExposeSwitch>(expose);
                if (switchExpose) {
                    auto found = findExposeByProperty(switchExpose->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }

                auto lockExpose = std::dynamic_pointer_cast<ZigbeeExposeLock>(expose);
                if (lockExpose) {
                    auto found = findExposeByProperty(lockExpose->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }

                auto lightExpose = std::dynamic_pointer_cast<ZigbeeExposeLight>(expose);
                if (lightExpose) {
                    auto found = findExposeByProperty(lightExpose->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }

                auto coverExpose = std::dynamic_pointer_cast<ZigbeeExposeCover>(expose);
                if (coverExpose) {
                    auto found = findExposeByProperty(coverExpose->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }

                auto fanExpose = std::dynamic_pointer_cast<ZigbeeExposeFan>(expose);
                if (fanExpose) {
                    auto found = findExposeByProperty(fanExpose->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }

                auto climateExpose = std::dynamic_pointer_cast<ZigbeeExposeClimate>(expose);
                if (climateExpose) {
                    auto found = findExposeByProperty(climateExpose->getFeatures(), property);
                    if (found) {
                        return found;
                    }
                }
            }
            return nullptr;
        }

        std::map<std::string, std::vector<std::shared_ptr<ZigbeeExpose>>> getExposesByEndpoint(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes) {
            std::map<std::string, std::vector<std::shared_ptr<ZigbeeExpose>>> result;

            try {
                for (const auto& expose : exposes) {
                    std::string endpoint = "";
                    if (expose->getEndpointName().has_value()) {
                        endpoint = expose->getEndpointName().value();
                    }

                    if (result.find(endpoint) == result.end()) {
                        result[endpoint] = std::vector<std::shared_ptr<ZigbeeExpose>>();
                    }
                    result[endpoint].push_back(expose);
                }
            } catch (const std::exception& e) {
                WARN("Error grouping exposes by endpoint: %s", e.what());
            }

            return result;
        }

        std::vector<std::shared_ptr<ZigbeeExpose>> getExposesForEndpoint(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes,
            const std::string& endpoint) {
            std::vector<std::shared_ptr<ZigbeeExpose>> result;

            try {
                for (const auto& expose : exposes) {
                    if (expose->getEndpointName().has_value()) {
                        if (expose->getEndpointName().value() == endpoint) {
                            result.push_back(expose);
                        }
                    } else if (endpoint.empty()) {
                        result.push_back(expose);
                    }
                }
            } catch (const std::exception& e) {
                WARN("Error filtering exposes by endpoint: %s", e.what());
            }

            return result;
        }

        CheckResultCode checkExposeKeyValue(
            const std::vector<std::shared_ptr<ZigbeeExpose>>& exposes,
            const std::string& key,
            const Json::Value& value) {
            CheckResultCode result = CheckResultCode::INVALID_KEY;
            auto expose = findExposeByProperty(exposes, key);
            if (expose) {
                if (!expose->hasSetAccess()) {
                    result = CheckResultCode::NO_ACCESS_SET;
                } else {
                    result = expose->checkValue(value);
                }
            }
            return result;
        }
    }
}

