#ifndef ZIGBEE_EXPOSES_HANDLER_H
#define ZIGBEE_EXPOSES_HANDLER_H

#include "common/util/json.h"
#include "common/util/log.h"

namespace zigbee {
    namespace expose {
        enum class CheckResultCode : uint16_t {
            NONE = 0,
            OK = 0x0001,
            INVALID_KEY = 0x0002,
            INVALID_VALUE = 0x0004,
            NOT_SUPPORTED_FEATURE_TYPE = 0x0008,
            NO_ACCESS_SET = 0x0010,
            CODE_ERROR = 0x0020,
        };
        // 비트 연산자 오버로딩
        inline CheckResultCode operator|(CheckResultCode a, CheckResultCode b) {
            return static_cast<CheckResultCode>(
                static_cast<unsigned int>(a) | static_cast<unsigned int>(b)
            );
        }
        inline CheckResultCode operator&(CheckResultCode a, CheckResultCode b) {
            return static_cast<CheckResultCode>(
                static_cast<unsigned int>(a) & static_cast<unsigned int>(b)
            );
        }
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