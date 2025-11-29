#pragma once

#include <json/json.h>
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
    void setExposes(const Json::Value& exposes);
    zigbee::expose::CheckResultCode checkExposeKeyValue(const std::string& key, const Json::Value& value);

private:
    Json::Value _exposes;
    Json::Value findExposeByProperty(const Json::Value& exposes, const std::string& property);
    zigbee::expose::CheckResultCode checkAvailableExposeValue(const Json::Value& expose, const Json::Value& value);
    zigbee::expose::CheckResultCode checkBinaryExposeValue(const Json::Value& expose, const Json::Value& value);
    zigbee::expose::CheckResultCode checkListExposeValue(const Json::Value& expose, const Json::Value& value);
    zigbee::expose::CheckResultCode checkNumericExposeValue(const Json::Value& expose, const Json::Value& value);
    zigbee::expose::CheckResultCode checkEnumExposeValue(const Json::Value& expose, const Json::Value& value);
    zigbee::expose::CheckResultCode checkTextExposeValue(const Json::Value& expose, const Json::Value& value);
    zigbee::expose::CheckResultCode checkCompositeExposeValue(const Json::Value& expose, const Json::Value& value);
};
