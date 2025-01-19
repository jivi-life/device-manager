#ifndef UTIL_LOG_H
#define UTIL_LOG_H

#include <iostream>
#include <string>
#include <ctime>
#include <chrono>
#include <iomanip>
#include <mutex>
#include <filesystem>
#include <vector>

#define LOG(format, ...) Util::Log::getInstance().printLog(__FILE__, __FUNCTION__, __LINE__, format, ##__VA_ARGS__)
#define WARN(format, ...) Util::Log::getInstance().printLog(__FILE__, __FUNCTION__, __LINE__, "\033[33m" format "\033[0m", ##__VA_ARGS__)
#define ERROR(format, ...) Util::Log::getInstance().printLog(__FILE__, __FUNCTION__, __LINE__, "\033[31m" format "\033[0m", ##__VA_ARGS__)

// FOR TEST
#define TEST(format, ...) Util::Log::getInstance().printLog(__FILE__, __FUNCTION__, __LINE__, "\033[32m" format "\033[0m", ##__VA_ARGS__)

namespace Util {
    class Log {
    public:
        static Log& getInstance() {
            static Log instance;
            return instance;
        }

        template<typename... Args>
        void printLog(const char* file, const char* function, int line, const char* format, Args... args) {
            std::lock_guard<std::mutex> lock(mutex_);
            auto now = std::chrono::system_clock::now();
            auto in_time_t = std::chrono::system_clock::to_time_t(now);
            std::tm buf;
            localtime_r(&in_time_t, &buf);

            std::cerr << "[" << std::put_time(&buf, "%Y-%m-%d %H:%M:%S") << "] "
                        << std::filesystem::path(file).filename().stem() << "::" << function << "(" << line << ") ";

            if constexpr (sizeof...(args) > 0) {
                int size = snprintf(nullptr, 0, format, args...) + 1;  // 필요한 크기 계산
                std::vector<char> buffer(size);
                snprintf(buffer.data(), size, format, args...);
                std::cerr << buffer.data();
            } else {
                std::cerr << format;
            }
            std::cerr << std::endl;
        }

    private:
        Log() = default;
        ~Log() = default;
        Log(const Log&) = delete;
        Log& operator=(const Log&) = delete;

        std::mutex mutex_;
    };
}

#endif // UTIL_LOG_H