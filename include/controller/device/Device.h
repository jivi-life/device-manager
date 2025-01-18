#ifndef DEVICE_H
#define DEVICE_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <chrono>
#include "util/json.h"

namespace device {
    // Set 요청 결과 return code
    enum RequestSetResult : int32_t {
        SUCCESS = 0,
        DEVICE_NOT_FOUND = 1,
        INVALID_REQUEST = 2,
        INVALID_KEY = 3,
        INVALID_VALUE = 4,
        UNKNOWN_ERROR = 5,
    };
}

class Device {
public:
    virtual ~Device() = default;
    virtual device::RequestSetResult requestSet(const std::string& requestJson) = 0;
};
#endif // DEVICE_H
