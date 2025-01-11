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
#include "util/utils.h"

namespace mtresponse {
    enum ErrorCode : uint8_t {
        TIMEOUT = 1,
        REQUEST_FAILED = 2,
    };
}

class MTResponse {
public:
    MTResponse();
    MTResponse(const std::vector<uint8_t>& data);
    MTResponse(mtresponse::ErrorCode errorCode);
    ~MTResponse() = default;

    bool isValid() const;
    zstack::Type getType() const;
    std::vector<uint8_t> getData() const;
    uint8_t getId() const;
    std::string getCommand() const;
    zstack::Subsystem getSubsystem() const;

    // Data get 함수는 Little Endian 역변환해서 return함.
    uint8_t getDataUint8(std::string dataName) const;
    uint16_t getDataUint16(std::string dataName) const;
    uint32_t getDataUint32(std::string dataName) const;
    uint64_t getDataIEEEAddr(std::string dataName) const;
    std::vector<uint8_t> getDataBuffer(std::string dataName) const;
    std::vector<uint8_t> getDataListUint8(std::string dataName) const;
    std::vector<uint16_t> getDataListUint16(std::string dataName) const;
    std::vector<uint64_t> getDataListIEEEAddr(std::string dataName) const;
    int8_t getDataInt8(std::string dataName) const;

protected:
    bool m_isValid;
    std::vector<uint8_t> m_rawData;
    zstack::Subsystem m_subsystem;
    uint8_t m_id;
    zstack::Type m_type;
    zstack::mtCmd m_mtCmd;
    std::vector<uint8_t> m_data;
    mtresponse::ErrorCode m_errorCode;

    std::vector<uint8_t> getDataByName(std::string dataName) const;
    bool isFcsValid(std::vector<uint8_t>& data) const;
};

#endif // MT_RESPONSE_H
