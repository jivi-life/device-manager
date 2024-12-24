#include "controller/device/ZCLFrameResponse.h"

ZCLFrameResponse::ZCLFrameResponse(std::vector<uint8_t> data) : ZCLFrame() {
    if(data.size() < 4) {
        isValidData = false;
        return;
    }

    // ZCL header 파싱.
    
    // 0-1 bit: Frame type
    // 2 bit: Manufacturer specific
    // 3 bit: Direction
    // 4 bit: Disable default response
    // 5-7 bit: Reserved
    frameType = static_cast<zcl::frame::Type>(data[0] & 0x03);
    manufacturerSpecific = (data[0] & 0x04) >> 2;
    direction = ((data[0] & 0x08) >> 3) ? zcl::frame::Direction::SERVER_TO_CLIENT : zcl::frame::Direction::CLIENT_TO_SERVER;
    disableDefaultResponse = (data[0] & 0x10) >> 4;

    if(manufacturerSpecific) {
        manufacturerCode = data[1] | (data[2] << 8); // Little Endian
        transactionSequenceNumber = data[3];
        commandIdentifier = data[4];
        zclFramePayload = std::vector<uint8_t>(data.begin() + 5, data.end());
    }else{
        manufacturerCode = 0;
        transactionSequenceNumber = data[1];
        commandIdentifier = data[2];
        zclFramePayload = std::vector<uint8_t>(data.begin() + 3, data.end());
    }

    for(auto it = zcl::COMMANDSINFO.begin(); it != zcl::COMMANDSINFO.end(); ++it) {
        if(it->second.ID == commandIdentifier) {
            commandDefinition = it->second;
            commandName = it->first;
            break;
        }
    }
    parseParameterData();
}

void ZCLFrameResponse::parseParameterData() {
    if(commandName == "readRsp") {
        uint16_t offset = 0;
        uint16_t previousLength = 0; // 이전 데이터의 길이.
        uint16_t previousLengthData = 0; // 이전 데이터 값을 현재 데이터의 길이로 사용할때 필요.

        while(offset < zclFramePayload.size()) {
            // readRsp의 parameters.
            // {"attrId", DataType::UINT16},
            // {"status", DataType::UINT8},
            // {"dataType", DataType::UINT8}, // status 가 0일때만 유효
            // {"attrData", DataType::USE_PREVIOUS_DATA_TYPE} // status 가 0일때만 유효
            uint16_t attrId = 0;
            for(zcl::Parameter param : commandDefinition.parameters) {
                uint16_t currentLength = 0;
                if(param.type == zcl::DataType::USE_PREVIOUS_DATA_TYPE) {
                    std::vector<uint8_t> previousData = std::vector<uint8_t>(zclFramePayload.begin() + offset - previousLength, zclFramePayload.begin() + offset);
                    previousLengthData = previousData[0] | (previousData.size() > 1 ? previousData[1] << 8 : 0);
                    currentLength = previousLengthData;
                }else{
                    currentLength = getZclDataTypeLength(param.type);
                }
                if(currentLength > 0) {
                    std::vector<uint8_t> currentData = std::vector<uint8_t>(zclFramePayload.begin() + offset, zclFramePayload.begin() + offset + currentLength);
                    offset += currentLength;
                    previousLength = currentLength;

                    if(param.name == "status" && currentData[0] != 0x00) break;
                    else if(param.name == "attrId") attrId = currentData[0] | currentData[1] << 8;
                    else if(param.name == "attrData") attributeData[attrId] = currentData;
                }else{
                    throw std::runtime_error("Invalid parameter data. 'readRsp', "+param.name+" offset:" + std::to_string(offset));
                }
            }
        }
    }
}

std::map<uint8_t, std::vector<uint8_t>> ZCLFrameResponse::getAttrData() const {
    return attributeData;
}

std::vector<uint8_t> ZCLFrameResponse::getAttrDataByAttrId(uint16_t attrId) const {
    return attributeData.at(attrId);
}

uint8_t ZCLFrameResponse::getAttrDataUint8(uint16_t attrId) const {
    return attributeData.at(attrId)[0];
}
uint16_t ZCLFrameResponse::getAttrDataUint16(uint16_t attrId) const {
    return static_cast<uint16_t>(attributeData.at(attrId)[0]) | (static_cast<uint16_t>(attributeData.at(attrId)[1] << 8));
}
uint32_t ZCLFrameResponse::getAttrDataUint32(uint16_t attrId) const {
    return static_cast<uint32_t>(attributeData.at(attrId)[0]) 
        | (static_cast<uint32_t>(attributeData.at(attrId)[1]) << 8) 
        | (static_cast<uint32_t>(attributeData.at(attrId)[2]) << 16) 
        | (static_cast<uint32_t>(attributeData.at(attrId)[3]) << 24);
}
uint64_t ZCLFrameResponse::getAttrDataUint64(uint16_t attrId) const {
    return static_cast<uint64_t>(attributeData.at(attrId)[0]) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[1]) << 8) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[2]) << 16) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[3]) << 24) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[4]) << 32) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[5]) << 40) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[6]) << 48) 
        | (static_cast<uint64_t>(attributeData.at(attrId)[7]) << 56);
}
int8_t ZCLFrameResponse::getAttrDataInt8(uint16_t attrId) const {
    return static_cast<int8_t>(getAttrDataUint8(attrId));
}
int16_t ZCLFrameResponse::getAttrDataInt16(uint16_t attrId) const {
    return static_cast<int16_t>(getAttrDataUint16(attrId));
}
int32_t ZCLFrameResponse::getAttrDataInt32(uint16_t attrId) const {
    return static_cast<int32_t>(getAttrDataUint32(attrId));
}
int64_t ZCLFrameResponse::getAttrDataInt64(uint16_t attrId) const {
    return static_cast<int64_t>(getAttrDataUint64(attrId));
}
bool ZCLFrameResponse::getAttrDataBoolean(uint16_t attrId) const {
    return attributeData.at(attrId)[0] != 0;
}
std::string ZCLFrameResponse::getAttrDataString(uint16_t attrId) const {
    const auto& data = attributeData.at(attrId);
    // 첫 바이트는 문자열 길이를 나타냄
    if (data.empty()) return "";
    size_t length = data[0];
    // 길이 체크
    if (length > data.size() - 1) length = data.size() - 1;
    // 데이터의 첫 바이트(길이)를 제외하고 문자열 생성
    return std::string(data.begin() + 1, data.begin() + 1 + length);
}