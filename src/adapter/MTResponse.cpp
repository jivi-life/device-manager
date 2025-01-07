#include "adapter/MTResponse.h"

MTResponse::MTResponse() : m_isValid(false) {}

MTResponse::MTResponse(const std::vector<uint8_t>& data) : m_rawData(data) {
    if(m_rawData.empty() || m_rawData.size() < 5 || !isFcsValid(m_rawData)) {
        m_isValid = false;
    }else {
        m_type = static_cast<zstack::Type>(m_rawData[2] & 0xE0); // 0xE0 = 1110 0000 범위가 Type.
        if(m_type == zstack::Type::SRSP || m_type == zstack::Type::SREQ || m_type == zstack::Type::AREQ){
            // SRSP, SREQ, AREQ 타입 중 하나라면.
            m_isValid = true;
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
}

MTResponse::MTResponse(mtresponse::ErrorCode errorCode) {
    m_isValid = false;
    m_errorCode = errorCode;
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

zstack::Type MTResponse::getType() const {
    return m_type;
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
    return utils::toUint8LE(bytes);
}

uint16_t MTResponse::getDataUint16(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    return utils::toUint16LE(bytes);
}

uint32_t MTResponse::getDataUint32(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    return utils::toUint32LE(bytes);
}

uint64_t MTResponse::getDataIEEEAddr(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);    
    return utils::toUint64LE(bytes);
}

// Buffer 타입 데이터는 LE 변환 안함. 그냥 씀.
std::vector<uint8_t> MTResponse::getDataBuffer(std::string dataName) const {
    return getDataByName(dataName);
}

int8_t MTResponse::getDataInt8(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return static_cast<int8_t>(bytes[0]);
}

std::vector<uint8_t> MTResponse::getDataByName(std::string dataName) const {
    std::vector<zstack::mtData> dataList;
    switch(m_type){
        case zstack::Type::SRSP:
        {
            if(!m_mtCmd.response.empty()) {
                // response 데이터에서 dataName과 일치하는 필드의 인덱스 찾기
                dataList = m_mtCmd.response;
            }
            break;
        }
        case zstack::Type::AREQ:
        case zstack::Type::SREQ:
        {
            if(!m_mtCmd.request.empty()) {
                // request 데이터에서 dataName과 일치하는 필드의 인덱스 찾기
                dataList = m_mtCmd.request;
            }
            break;
        }
        default:
            ERROR("Invalid type: %d", static_cast<int>(m_type));
            return {};
    }

    std::vector<uint8_t> result;
    size_t offset = 0;
    try{
        std::string prevName = "";
        for(const auto& mtData : dataList) {
            uint8_t mtDataLength = mtData.size();
            if(mtDataLength == 0) {
                // BUFFER, LIST 타입인 경우 이전 필드 데이터가 length임.
                uint8_t multiple = (mtData.type == zstack::ParameterType::LIST_NETWORK) ? 8 : (mtData.type == zstack::ParameterType::LIST_UINT16) ? 2 : 1;
                mtDataLength = getDataUint8(prevName) * multiple;
                if(mtDataLength == 0) break; // 이전 필드 데이터인 length 값까지도 0인 경우.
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
        ERROR("%s : %s", dataName.c_str(), e.what());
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