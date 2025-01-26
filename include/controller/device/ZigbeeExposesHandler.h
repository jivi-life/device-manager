#ifndef ZIGBEE_EXPOSES_HANDLER_H
#define ZIGBEE_EXPOSES_HANDLER_H

#include "util/json.h"
#include "util/log.h"

namespace zigbee {
    namespace expose {
        enum CheckResultCode : uint8_t {
            OK = 0,
            INVALID_KEY = 1,
            INVALID_VALUE = 2,
            NOT_SUPPORTED_FEATURE_TYPE = 3,
            NO_ACCESS_SET = 4,
            CODE_ERROR = 5,
        };
    }
}

class ZigbeeExposesHandler {
public:
    ZigbeeExposesHandler();
    ~ZigbeeExposesHandler();
    void setExposes(const json& exposes);
    zigbee::expose::CheckResultCode checkExposeKeyValue(const std::string& key, const json& value);

private:
    json _exposes;
    json findExposeByProperty(const json& exposes, const std::string& property);
    zigbee::expose::CheckResultCode checkAvailableExposeValue(const json& expose, const json& value);
    zigbee::expose::CheckResultCode checkBinaryExposeValue(const json& expose, const json& value);
    zigbee::expose::CheckResultCode checkListExposeValue(const json& expose, const json& value);
    zigbee::expose::CheckResultCode checkNumericExposeValue(const json& expose, const json& value);
    zigbee::expose::CheckResultCode checkEnumExposeValue(const json& expose, const json& value);
    zigbee::expose::CheckResultCode checkTextExposeValue(const json& expose, const json& value);
    zigbee::expose::CheckResultCode checkCompositeExposeValue(const json& expose, const json& value);
};

#endif // ZIGBEE_EXPOSES_HANDLER_H