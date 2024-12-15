#include "adapter/MTResponse.h"

MTResponse::MTResponse(const std::vector<uint8_t>& data) : m_rawData(data) {
    if(m_rawData.empty() || m_rawData.size() < 5 || !isFcsValid(m_rawData)) {
        m_isValid = false;
    }else if((m_rawData[2] & (zstack::Type::SRSP | zstack::Type::SREQ | zstack::Type::AREQ)) > 0){
        // SRSP, SREQ, AREQ 타입 중 하나라면.
        m_isValid = true;
        m_type = static_cast<zstack::Type>(m_rawData[2] & 0xE0); // 0xE0 = 1110 0000 범위가 Type.
        m_subsystem = static_cast<zstack::Subsystem>(m_rawData[2] & 0x1F); // 0x1F = 0001 1111 범위가 subsystem.
        
        // mtCmd 찾기
        const auto& cmdList = zstack::MT_CMD.at(m_subsystem);
        auto it = std::find_if(cmdList.begin(), cmdList.end(), [&](const zstack::mtCmd& cmd) {
            return cmd.id == m_rawData[3];
        });
        if(it != cmdList.end()) {
            m_mtCmd = *it;
        }

        uint8_t dataLength = m_rawData[1];
        // 데이터 길이가 유효하고 전체 패킷 크기가 충분한 경우에만 데이터 추출
        if (dataLength > 0 && m_rawData.size() >= dataLength + 4) {
            m_data.assign(m_rawData.begin() + 4, m_rawData.begin() + 4 + dataLength);
        }
    }
}

bool MTResponse::isFcsValid(std::vector<uint8_t>& data) const {
    uint8_t fcs = 0;
    for (size_t i = 1; i < data.size() - 1; i++) {
        fcs ^= data[i];
    }
    
    return fcs == data.back();
}

bool MTResponse::isValid() const {
    return m_isValid;
}

std::vector<uint8_t> MTResponse::getData() const {
    return m_data;
}

uint8_t MTResponse::getId() const {
    return m_mtCmd.id;
}

std::string MTResponse::getCommand() const {
    return m_mtCmd.name;
}

zstack::Subsystem MTResponse::getSubsystem() const {
    return m_subsystem;
}

uint8_t MTResponse::getDataUint8(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return bytes[0];
}

uint16_t MTResponse::getDataUint16(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return bytes[0] | (bytes[1] << 8);
}

uint32_t MTResponse::getDataUint32(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (bytes[3] << 24);
}

uint64_t MTResponse::getDataIEEEAddr(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return static_cast<uint64_t>(bytes[0]) |
           (static_cast<uint64_t>(bytes[1]) << 8) |
           (static_cast<uint64_t>(bytes[2]) << 16) |
           (static_cast<uint64_t>(bytes[3]) << 24) |
           (static_cast<uint64_t>(bytes[4]) << 32) |
           (static_cast<uint64_t>(bytes[5]) << 40) |
           (static_cast<uint64_t>(bytes[6]) << 48) |
           (static_cast<uint64_t>(bytes[7]) << 56);
}

// Buffer 타입 데이터는 LE 변환 안함. 그냥 씀.
std::vector<uint8_t> MTResponse::getDataBuffer(std::string dataName, uint8_t length) const {
    std::vector<uint8_t> result;
    if(!m_mtCmd.response.empty()) {
        // response 데이터에서 dataName과 일치하는 필드의 인덱스 찾기
        size_t offset = 0;
        try{
            for(const auto& mtData : m_mtCmd.response) {
                if(mtData.name == dataName) {
                    // 찾은 필드의 length 크기만큼 data에서 추출
                    result.assign(m_data.begin() + offset, m_data.begin() + offset + length);
                    break;
                }
                offset += mtData.size();
            }
        }catch(const std::exception& e){
            LOG("ERROR: getDataBuffer(%s) - %s", dataName.c_str(), e.what());
        }
    }
    
    return result;
}

int8_t MTResponse::getDataInt8(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return static_cast<int8_t>(bytes[0]);
}

std::vector<uint8_t> MTResponse::getDataByName(std::string dataName) const {
    std::vector<uint8_t> result;
    switch(m_type){
        case zstack::Type::SRSP:
        {
            if(!m_mtCmd.response.empty()) {
                // response 데이터에서 dataName과 일치하는 필드의 인덱스 찾기
                size_t offset = 0;
                try{
                    std::string prevName = "";
                    for(const auto& mtData : m_mtCmd.response) {
                        uint8_t mtDataLength = mtData.size();
                        if(mtDataLength == 0) {
                            // BUFFER, LIST 타입인 경우 이전 필드 데이터가 length임.
                            uint8_t multiple = (mtData.type == zstack::ParameterType::LIST_NETWORK) ? 8 : (mtData.type == zstack::ParameterType::LIST_UINT16) ? 2 : 1;
                            mtDataLength = getDataUint8(prevName) * multiple;
                        }
                        if(mtData.name == dataName) {
                            // 찾은 필드의 데이터 크기만큼 data에서 추출
                            result.assign(m_data.begin() + offset, m_data.begin() + offset + mtDataLength);
                            break;
                        }
                        offset += mtDataLength;
                        prevName = mtData.name;
                    }
                }catch(const std::exception& e){
                    LOG("ERROR: getDataByName(%s) - %s", dataName.c_str(), e.what());
                }
            }
            break;
        }
        case zstack::Type::AREQ:
        case zstack::Type::SREQ:
        {
            if(!m_mtCmd.request.empty()) {
                // request 데이터에서 dataName과 일치하는 필드의 인덱스 찾기
                size_t offset = 0;
                try{
                    std::string prevName = "";
                    for(const auto& mtData : m_mtCmd.request) {
                        uint8_t mtDataLength = mtData.size();
                        if(mtDataLength == 0) {
                            // BUFFER, LIST 타입인 경우 이전 필드 데이터가 length임.
                            uint8_t multiple = (mtData.type == zstack::ParameterType::LIST_NETWORK) ? 8 : (mtData.type == zstack::ParameterType::LIST_UINT16) ? 2 : 1;
                            mtDataLength = getDataUint8(prevName) * multiple;
                            if(mtDataLength == 0) break; // 이전 필드 데이터인 length 값이 0인 경우.
                        }
                        if(mtData.name == dataName) {
                            result.assign(m_data.begin() + offset, m_data.begin() + offset + mtDataLength);
                            break;
                        }
                        offset += mtDataLength;
                        prevName = mtData.name;
                    }
                }catch(const std::exception& e){
                    LOG("ERROR: getDataByName(%s) - %s", dataName.c_str(), e.what());
                }
            }
            break;
        }
        default:
            throw std::invalid_argument("ERROR: getDataByName() - Invalid type: " + std::to_string(static_cast<int>(m_type)));
    }
    return result;
}

std::vector<uint8_t> MTResponse::getDataListUint8(std::string dataName) const {
    return getDataByName(dataName);
}

std::vector<uint16_t> MTResponse::getDataListUint16(std::string dataName) const {
    std::vector<uint8_t> result8 = getDataByName(dataName);
    std::vector<uint16_t> result16;
    for(size_t i = 0; i < result8.size(); i += 2) {
        result16.push_back(static_cast<uint16_t>(result8[i]) | (static_cast<uint16_t>(result8[i + 1]) << 8));
    }
    return result16;
}

std::vector<uint64_t> MTResponse::getDataListIEEEAddr(std::string dataName) const {
    std::vector<uint8_t> result8 = getDataByName(dataName);
    std::vector<uint64_t> result64;
    for(size_t i = 0; i < result8.size(); i += 8) {
        uint64_t addr = static_cast<uint64_t>(result8[i]) |
                        (static_cast<uint64_t>(result8[i+1]) << 8) |
                        (static_cast<uint64_t>(result8[i+2]) << 16) |
                        (static_cast<uint64_t>(result8[i+3]) << 24) |
                        (static_cast<uint64_t>(result8[i+4]) << 32) |
                        (static_cast<uint64_t>(result8[i+5]) << 40) |
                        (static_cast<uint64_t>(result8[i+6]) << 48) |
                        (static_cast<uint64_t>(result8[i+7]) << 56);
        result64.push_back(addr);
    }
    return result64;
}