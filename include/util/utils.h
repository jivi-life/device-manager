#ifndef UTILS_H
#define UTILS_H

#include <vector>
#include <string>
#include "zigbeespec/zstack.h"
#include <iomanip>
#include <sstream>
#include "util/log.h"
namespace utils {
    
    inline std::string hexString(const std::vector<uint8_t>& data) {
        if(data.empty()) return "empty data";
        std::stringstream ss;
        for (size_t i = 0; i < data.size(); i++) {
            ss << std::hex << std::setw(2) << std::setfill('0') << (int)data[i];
            if (i < data.size() - 1) ss << " ";  // 가독성을 위해 공백 추가
        }
        return ss.str();
    }

    inline std::string hex16String(const std::vector<uint16_t>& data) {
        if(data.empty()) return "empty data";
        std::stringstream ss;
        for (size_t i = 0; i < data.size(); i++) {
            ss << std::hex << std::setw(4) << std::setfill('0') << (int)data[i];
            if (i < data.size() - 1) ss << " ";  // 가독성을 위해 공백 추가
        }
        return ss.str();
    }

    inline std::vector<uint8_t> convertToLittleEndian(const std::vector<uint8_t>& data, zstack::ParameterType type = zstack::ParameterType::VECTOR_REVERSE) {
        switch(type) {
            case zstack::ParameterType::UINT8:
            case zstack::ParameterType::INT8:
                return data;
            case zstack::ParameterType::UINT16:
                return {data[1], data[0]};
            case zstack::ParameterType::UINT32:
                return {data[3], data[2], data[1], data[0]};
            case zstack::ParameterType::IEEEADDR:
                return {data[7], data[6], data[5], data[4], data[3], data[2], data[1], data[0]};
            case zstack::ParameterType::BUFFER8:
            case zstack::ParameterType::BUFFER16:
            case zstack::ParameterType::BUFFER18:
            case zstack::ParameterType::BUFFER32:
            case zstack::ParameterType::BUFFER42:
            case zstack::ParameterType::BUFFER100:
            case zstack::ParameterType::BUFFER:
            case zstack::ParameterType::LIST_UINT8:
                return data;
            case zstack::ParameterType::LIST_UINT16:
            {
                if(data.size() > 0 && data.size() % 2 == 0) {
                    std::vector<uint8_t> result;
                    result.reserve(data.size());
                    for(size_t i = 0; i < data.size(); i += 2) {
                        result.push_back(data[i+1]);
                        result.push_back(data[i]);
                    }
                    return result;
                }
                return data;
            }
            case zstack::ParameterType::LIST_NETWORK:
            {
                if(data.size() > 0 && data.size() % 8 == 0) {
                    std::vector<uint8_t> result;
                    result.reserve(data.size());
                    for(size_t i = 0; i < data.size(); i += 8) {
                        result.push_back(data[i+7]);
                        result.push_back(data[i+6]); 
                        result.push_back(data[i+5]);
                        result.push_back(data[i+4]);
                        result.push_back(data[i+3]);
                        result.push_back(data[i+2]);
                        result.push_back(data[i+1]);
                        result.push_back(data[i]);
                    }
                    return result;
                }
                return data;
            }
            case zstack::ParameterType::VECTOR_REVERSE:
            {
                if (data.empty()) return data;
                std::vector<uint8_t> result(data.size());
                std::reverse_copy(data.begin(), data.end(), result.begin());
                return result;
            }
            default:
                throw std::invalid_argument("ERROR: Invalid parameter type: " + std::to_string(static_cast<int>(type)));
        }
    }

    inline uint64_t getCurrentTimestamp() {
        return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    }

    inline std::string toCharString(const std::vector<uint8_t>& data) {
        std::string result(data.begin(), data.end());
        return result;
    }

    inline uint8_t toUint8LE(const std::vector<uint8_t>& data) {
        if(data.empty()) return 0;
        return data[0];
    }

    inline uint16_t toUint16LE(const std::vector<uint8_t>& data) {
        if(data.empty()) return 0;
        return static_cast<uint16_t>(data[0]) |
               (static_cast<uint16_t>(data[1]) << 8);
    }

    inline uint32_t toUint32LE(const std::vector<uint8_t>& data) {
        if(data.empty()) return 0;
        return static_cast<uint32_t>(data[0]) |
               (static_cast<uint32_t>(data[1]) << 8) |
               (static_cast<uint32_t>(data[2]) << 16) |
               (static_cast<uint32_t>(data[3]) << 24);
    }

    inline uint64_t toUint64LE(const std::vector<uint8_t>& data) {
        if(data.empty()) return 0;
        return static_cast<uint64_t>(data[0]) |
               (static_cast<uint64_t>(data[1]) << 8) |
               (static_cast<uint64_t>(data[2]) << 16) |
               (static_cast<uint64_t>(data[3]) << 24) |
               (static_cast<uint64_t>(data[4]) << 32) |
               (static_cast<uint64_t>(data[5]) << 40) |
               (static_cast<uint64_t>(data[6]) << 48) |
               (static_cast<uint64_t>(data[7]) << 56);
    }

    inline uint8_t toUint8(const std::vector<uint8_t>& data) {
        if(data.empty()) return 0;
        return data[0];
    }

    inline uint16_t toUint16(const std::vector<uint8_t>& data) {
        if(data.empty() || data.size() < 2) return 0;
        return static_cast<uint16_t>(data[1]) |
               (static_cast<uint16_t>(data[0]) << 8);
    }

    inline uint32_t toUint32(const std::vector<uint8_t>& data) {
        if(data.empty() || data.size() < 4) return 0;
        return static_cast<uint32_t>(data[3]) |
               (static_cast<uint32_t>(data[2]) << 8) |
               (static_cast<uint32_t>(data[1]) << 16) |
               (static_cast<uint32_t>(data[0]) << 24);
    }

    inline uint64_t toUint64(const std::vector<uint8_t>& data) {
        if(data.empty() || data.size() < 8) return 0;
        return static_cast<uint64_t>(data[7]) |
               (static_cast<uint64_t>(data[6]) << 8) |
               (static_cast<uint64_t>(data[5]) << 16) |
               (static_cast<uint64_t>(data[4]) << 24) |
               (static_cast<uint64_t>(data[3]) << 32) |
               (static_cast<uint64_t>(data[2]) << 40) |
               (static_cast<uint64_t>(data[1]) << 48) |
               (static_cast<uint64_t>(data[0]) << 56);
    }
}

#endif