#ifndef DBUS_ENUMS_H
#define DBUS_ENUMS_H

namespace dbus {
    enum ResultCode : int {
        SUCCESS = 0,
        SUCCESS_WITH_SOME_FAILED = 1, // 일부 요청은 성공, 일부 요청은 실패한 경우
        DEVICE_NOT_FOUND = 2,
        INVALID_REQUEST = 3,
        INVALID_KEY = 4,
        INVALID_VALUE = 5,
        NO_ACCESS_SET = 6,
        RESPONSE_TIMEOUT = 7,
        UNKNOWN_ERROR = 8,
        PERMITJOIN_ALREADY_RUNNING = 9,
        PERMITJOIN_NOT_RUNNING = 10,
        CODE_ERROR = 11,
    };

    inline std::string getResultCodeString(const ResultCode& resultCode) {
        switch(resultCode) {
            case ResultCode::SUCCESS: return "SUCCESS";
            case ResultCode::SUCCESS_WITH_SOME_FAILED: return "SUCCESS_WITH_SOME_FAILED";
            case ResultCode::DEVICE_NOT_FOUND: return "DEVICE_NOT_FOUND";
            case ResultCode::INVALID_REQUEST: return "INVALID_REQUEST";
            case ResultCode::INVALID_KEY: return "INVALID_KEY";
            case ResultCode::INVALID_VALUE: return "INVALID_VALUE";
            case ResultCode::NO_ACCESS_SET: return "NO_ACCESS_SET";
            case ResultCode::RESPONSE_TIMEOUT: return "RESPONSE_TIMEOUT";
            case ResultCode::UNKNOWN_ERROR: return "UNKNOWN_ERROR";
            case ResultCode::PERMITJOIN_ALREADY_RUNNING: return "PERMITJOIN_ALREADY_RUNNING";
            case ResultCode::PERMITJOIN_NOT_RUNNING: return "PERMITJOIN_NOT_RUNNING";
            case ResultCode::CODE_ERROR: return "CODE_ERROR";
            default: return "UNDEFINED_ERROR";
        }
    }
}

#endif // DBUS_ENUMS_H