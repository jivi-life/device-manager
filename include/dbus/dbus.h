#ifndef DBUS_ENUMS_H
#define DBUS_ENUMS_H

namespace dbus {
    enum ResultCode : int {
        SUCCESS = 0,
        DEVICE_NOT_FOUND = 1,
        INVALID_REQUEST = 2,
        INVALID_KEY = 3,
        INVALID_VALUE = 4,
        RESPONSE_TIMEOUT = 5,
        UNKNOWN_ERROR = 6,
        PERMITJOIN_ALREADY_RUNNING = 7,
        PERMITJOIN_NOT_RUNNING = 8,
    };
}

#endif // DBUS_ENUMS_H