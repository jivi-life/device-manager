#ifndef UTILS_H
#define UTILS_H

#include <vector>
#include <string>
#include "zigbeespec/zstack.h"

namespace Utils {
    inline std::vector<uint8_t> convertToLittleEndian(const std::vector<uint8_t>& data, zstack::ParameterType type) {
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
                return data;
            case zstack::ParameterType::LIST_UINT8:
            case zstack::ParameterType::LIST_UINT16:
            case zstack::ParameterType::LIST_NETWORK:
            default:
                throw std::invalid_argument("ERROR: Invalid parameter type: " + std::to_string(static_cast<int>(type)));
        }
    }
}

#endif