#ifndef MT_RESPONSE_H
#define MT_RESPONSE_H

#include <vector>
#include <cstdint>
#include <string>
#include "zigbeespec/zstack.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

class MTResponse {
public:
    MTResponse(const std::vector<uint8_t>& data);
    ~MTResponse() = default;

    bool isValid() const;
    std::vector<uint8_t> getData() const;
    uint8_t getId() const;
    uint8_t getSubsystem() const;
    uint8_t getDataInt8(std::string dataName) const;
    uint32_t getDataInt32(std::string dataName) const;
    std::string getDataString(std::string dataName) const;

private:
    bool m_isValid;
    std::vector<uint8_t> m_rawData;
    uint8_t m_subsystem;
    uint8_t m_id;
    std::vector<uint8_t> m_data;

    std::vector<uint8_t> getDataByName(std::string dataName) const;
};

#endif // MT_RESPONSE_H
