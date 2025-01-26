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
}

#endif // DBUS_ENUMS_H