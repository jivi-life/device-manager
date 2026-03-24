#pragma once

#include <cstdint>
#include <string>

namespace zigbee {
    namespace expose {
        enum class Type {
            NUMERIC,
            BINARY,
            ENUM,
            COMPOSITE,
            LIST,
            TEXT,
            SWITCH,
            LOCK,
            LIGHT,
            COVER,
            FAN,
            CLIMATE
        };

        // Access bits: bit0=STATE, bit1=SET, bit2=GET
        constexpr int ACCESS_STATE = 0x01;
        constexpr int ACCESS_SET = 0x02;
        constexpr int ACCESS_GET = 0x04;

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

        struct Preset {
            std::string description;
            std::string name;
            int value;
        };
    }
}

