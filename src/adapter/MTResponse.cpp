#include "adapter/MTResponse.h"
#include "util/log.h"

MTResponse::MTResponse(const std::vector<uint8_t>& data) : m_rawData(data) {
    if(m_rawData.empty() || m_rawData.size() < 5) {
        m_isValid = false;
    }else{
        m_isValid = true;
        // 기본 필드 설정
        m_id = m_rawData[3];
        m_subsystem = m_rawData[2] - zstack::Type::SRSP;
        uint8_t dataLength = m_rawData[1];
        
        // 데이터 길이가 유효하고 전체 패킷 크기가 충분한 경우에만 데이터 추출
        if (dataLength > 0 && m_rawData.size() >= dataLength + 4) {
            m_data.assign(m_rawData.begin() + 4, m_rawData.begin() + 4 + dataLength);
        }
    }
}

bool MTResponse::isValid() const {
    return m_isValid;
}

std::vector<uint8_t> MTResponse::getData() const {
    return m_data;
}

uint8_t MTResponse::getId() const {
    return m_id;
}

uint8_t MTResponse::getSubsystem() const {
    return m_subsystem;
}

uint8_t MTResponse::getDataInt8(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return bytes[0];
}

uint32_t MTResponse::getDataInt32(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return 0;
    }
    return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (bytes[3] << 24);
}

std::string MTResponse::getDataString(std::string dataName) const {
    std::vector<uint8_t> bytes = getDataByName(dataName);
    if(bytes.empty()) {
        return "";
    }

    std::stringstream ss;
    for(const auto& byte : bytes) {
        ss << std::uppercase << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    return ss.str();
}

std::vector<uint8_t> MTResponse::getDataByName(std::string dataName) const {
    // MT_CMD에서 subsystem, id에 해당하는 response 찾기
    const auto& cmdList = zstack::MT_CMD[m_subsystem];
    auto it = std::find_if(cmdList.begin(), cmdList.end(), [&](const zstack::mtCmd& cmd) {
        return cmd.id == m_id;
    });

    std::vector<uint8_t> result;
    if(it != cmdList.end() && !it->response.empty()) {
        // response 데이터에서 dataName과 일치하는 필드의 인덱스 찾기
        size_t offset = 0;
        for(const auto& mtData : it->response) {
            if(mtData.name == dataName) {
                // 찾은 필드의 데이터 크기만큼 data에서 추출
                result.assign(m_data.begin() + offset, m_data.begin() + offset + mtData.length);
                break;
            }
            offset += mtData.length;
        }
    }
    
    return result;
}