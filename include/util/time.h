#ifndef TIME_H
#define TIME_H

#include <chrono>
#include <iomanip>
#include <sstream>

namespace time {
    static const std::string DEFAULT_TIME_FORMAT = "%Y-%m-%dT%H-%M-%S";

    inline std::string getCurrentTimeString(const std::string& format = DEFAULT_TIME_FORMAT) {
        auto now = std::chrono::system_clock::now();
        return getTimeString(now, format);
    }

    inline std::string getTimeString(const std::chrono::system_clock::time_point& timePoint, const std::string& format = DEFAULT_TIME_FORMAT) {
        auto now_c = std::chrono::system_clock::to_time_t(timePoint);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&now_c), format.c_str());
        return ss.str();
    }
}

#endif // TIME_H