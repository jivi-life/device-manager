#include "controller/device/ZCLFrameResponse.h"

ZCLFrameResponse::ZCLFrameResponse(std::vector<uint8_t> data, bool needParse) : ZCLFrame() {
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
        zclFrameHeader = std::vector<uint8_t>(data.begin(), data.begin() + 5);
        zclFramePayload = std::vector<uint8_t>(data.begin() + 5, data.end());
    }else{
        manufacturerCode = std::nullopt;
        transactionSequenceNumber = data[1];
        commandIdentifier = data[2];
        zclFrameHeader = std::vector<uint8_t>(data.begin(), data.begin() + 3);
        zclFramePayload = std::vector<uint8_t>(data.begin() + 3, data.end());
    }

    for(auto it = zcl::cluster::GLOBALCOMMANDS.begin(); it != zcl::cluster::GLOBALCOMMANDS.end(); ++it) {
        if(it->second.ID == commandIdentifier) {
            commandDefinition = it->second;
            commandName = it->first;
            break;
        }
    }

    // Header 데이터만 필요한 경우가 있어서 옵션으로 처리.
    if(needParse) parseParameterData();
}

void ZCLFrameResponse::parseParameterData() {
    if(frameType == zcl::frame::Type::GLOBAL) {
        // global command
        uint16_t offset = 0;
        if(commandDefinition.parseStrategy == zcl::cluster::ParseStrategy::ONEOF) {
            // ONEOF 이면 반복되는 parameter 앞에 반복되지 않는 데이터 'Discovery complete'(1byte) 값이 있음.
            // 'Discovery complete' : 0이면 뒤에 조회 할 것이 더 있는것이고 1이면 전부 조회 된 것.
            offset = 1;
        }

        while(offset < zclFramePayload.size()) {
            std::map<std::string, std::vector<uint8_t>> insertKeyValue; // parameter 단위로 만들어진 key-value.
            for(zcl::cluster::Parameter param : commandDefinition.parameters) {
                zcl::DataType dataType = param.type;
                uint16_t currentParamLength = getZclDataTypeLength(dataType);
                if(currentParamLength == 0){
                    if(dataType == zcl::DataType::USE_PREVIOUS_DATA_TYPE) { // Global command 에만 있는 type.
                        // 이전 파싱 데이터의 'dataType' 값을 사용.
                        dataType = static_cast<zcl::DataType>(insertKeyValue["dataType"][0]);
                        currentParamLength = getZclDataTypeLength(dataType);
                        if(currentParamLength == 0) {
                            if(dataType == zcl::DataType::CHAR_STR || dataType == zcl::DataType::OCTET_STR) {
                                // 첫번째 값이 string length.
                                currentParamLength = zclFramePayload[offset];
                                offset += 1;
                            }else if(dataType == zcl::DataType::LONG_CHAR_STR || dataType == zcl::DataType::LONG_OCTET_STR) {
                                // 처음 두 값이 string length.
                                currentParamLength = zclFramePayload[offset] | (zclFramePayload[offset + 1] << 8);
                                offset += 2;
                            }
                        }
                    }
                    if(currentParamLength == 0) {
                        LOG("ERROR : parsing failed. commandName:%s, param:%s", commandName.c_str(), param.name.c_str());
                        return;
                    }
                }
                std::vector<uint8_t> parsedValue = std::vector<uint8_t>(zclFramePayload.begin() + offset, zclFramePayload.begin() + offset + currentParamLength);
                if(isNeedLE(dataType)) insertKeyValue[param.name] = utils::convertToLittleEndian(parsedValue);
                else insertKeyValue[param.name] = parsedValue;
                offset += currentParamLength;
                if(offset >= zclFramePayload.size()) break;
            }
            parsedPayload_global.push_back(insertKeyValue);
        }

        // FOR TEST : parsedPayload_global 출력.
        std::string forTestLog = commandName + " : ";
        for(std::map<std::string, std::vector<uint8_t>> plMap : parsedPayload_global) {
            for(auto [key, value] : plMap) {
                forTestLog += "{" + key + ":" + utils::hexString(value) + "} ";
            }
        }
        LOG("FOR TEST : zclFramePayload(len=%d):%s, parsedPayload_global:%s", zclFramePayload.size(), utils::hexString(zclFramePayload).c_str(), forTestLog.c_str());
    }else{
        // specific command
        LOG("FOR TEST : parsedPayload_specific:%s", utils::hexString(zclFramePayload).c_str());
    }
}

std::vector<std::map<std::string, std::vector<uint8_t>>> ZCLFrameResponse::getParsedPayload_global() const {
    return parsedPayload_global;
}
std::map<std::string, std::vector<uint8_t>> ZCLFrameResponse::getParsedPayload_specific() const {
    return parsedPayload_specific;
}