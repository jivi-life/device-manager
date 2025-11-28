#include "common/util/log.h"
#include <platform/logging/LogV.h>
#include <cstdarg>

namespace util {

Log& Log::GetInstance() {
    static Log instance;
    return instance;
}

} // namespace util

// CHIP 로깅 구현
namespace chip {
namespace Logging {
namespace Platform {

void LogV(const char * module, uint8_t category, const char * msg, va_list v) {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm buf;
    localtime_r(&in_time_t, &buf);

    std::cerr << "[" << std::put_time(&buf, "%Y-%m-%d %H:%M:%S") << "] "
              << "[CHIP:" << module << "] ";

    vfprintf(stderr, msg, v);
    std::cerr << std::endl;
}

} // namespace Platform
} // namespace Logging
} // namespace chip
