#ifndef MT_RESPONSE_H
#define MT_RESPONSE_H

#include <vector>
#include <cstdint>
#include <string>
#include "zigbeespec/zstack.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include "util/log.h"

class MTResponse {
public:
    MTResponse(const std::vector<uint8_t>& data);
    ~MTResponse() = default;

    bool isValid() const;
    std::vector<uint8_t> getData() const;
    uint8_t getId() const;
    std::string getCommand() const;
    uint8_t getSubsystem() const;

    // Data get 함수는 Little Endian 역변환해서 return함.
    uint8_t getDataUint8(std::string dataName) const;
    uint16_t getDataUint16(std::string dataName) const;
    uint32_t getDataUint32(std::string dataName) const;
    uint64_t getIEEEAddr(std::string dataName) const;
    std::vector<uint8_t> getBuffer(std::string dataName, uint8_t length) const;
    std::vector<uint8_t> getListUint8(std::string dataName) const;
    std::vector<uint16_t> getListUint16(std::string dataName) const;
    // std::vector<uint64_t> getListIEEEAddr(std::string dataName) const;
    int8_t getDataInt8(std::string dataName) const;

protected:
    bool m_isValid;
    std::vector<uint8_t> m_rawData;
    uint8_t m_subsystem;
    uint8_t m_id;
    zstack::mtCmd m_mtCmd;
    std::vector<uint8_t> m_data;

    std::vector<uint8_t> getDataByName(std::string dataName) const;
    bool isFcsValid(std::vector<uint8_t>& data) const;
};

#endif // MT_RESPONSE_H
