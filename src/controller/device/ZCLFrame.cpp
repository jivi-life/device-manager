#include "controller/device/ZCLFrame.h"

// zcl::COMMANDSINFO 에서 정의된 명령어 정보를 사용하여 ZCLFrame을 생성하는 클래스.
// Device로 요청할때(Client to Server), Device로부터 응답을 받을때(Server to Client) 모두 사용한다.

uint8_t ZCLFrame::zclFrameTransactionId = 0;
std::mutex ZCLFrame::zclFrameTransactionIdMutex;

ZCLFrame::ZCLFrame(std::vector<uint8_t> data) {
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
}

// Client to Server
ZCLFrame::ZCLFrame(std::string commandName, std::vector<uint8_t> data) : requestData(data) {
    if(zcl::COMMANDSINFO.find(commandName) == zcl::COMMANDSINFO.end()) {
        throw std::runtime_error("Invalid command name");
    }
    commandDefinition = zcl::COMMANDSINFO.at(commandName);
    this->commandName = commandName;
    // ZCL header 기본값.
    frameType = zcl::frame::Type::GLOBAL;
    manufacturerSpecific = false;
    direction = zcl::frame::Direction::CLIENT_TO_SERVER;
    disableDefaultResponse = true; // false = 응답이 필요함, true = 응답이 필요없음(error 발생시에만 응답)
    transactionSequenceNumber = getNextZclFrameTransactionId();
    commandIdentifier = commandDefinition.ID;

    createRequestHeader();
    createRequestPayload();
}

// ZCL Frame Data : Header + Payload. 만들어진 frame은 AF-dataRequest 요청에 data로 사용.
std::vector<uint8_t> ZCLFrame::getFrameData() const {
    std::vector<uint8_t> frame;
    frame.insert(frame.end(), zclFrameHeader.begin(), zclFrameHeader.end());
    frame.insert(frame.end(), zclFramePayload.begin(), zclFramePayload.end());
    return frame;
}

uint8_t ZCLFrame::getFrameLength() const {
    return zclFrameHeader.size() + zclFramePayload.size();
}

void ZCLFrame::setFrameType(zcl::frame::Type frameType) {
    this->frameType = frameType;
    createRequestHeader();
}

void ZCLFrame::setManufacturerSpecific(bool manufacturerSpecific) {
    this->manufacturerSpecific = manufacturerSpecific;
    createRequestHeader();
}

void ZCLFrame::setDirection(zcl::frame::Direction direction) {
    this->direction = direction;
    createRequestHeader();
}

void ZCLFrame::setDisableDefaultResponse(bool disableDefaultResponse) {
    this->disableDefaultResponse = disableDefaultResponse;
    createRequestHeader();
}

zcl::frame::Type ZCLFrame::getFrameType() const {
    return frameType;
}

zcl::frame::Direction ZCLFrame::getDirection() const {
    return direction;
}

uint8_t ZCLFrame::getZclFrameTransactionId() const {
    return transactionSequenceNumber;
}

uint8_t ZCLFrame::getCommandIdentifier() const {
    return commandIdentifier;
}

bool ZCLFrame::getDisableDefaultResponse() const {
    return disableDefaultResponse;
}

bool ZCLFrame::hasResponse() const {
    return commandDefinition.response.has_value();
}

uint8_t ZCLFrame::getResponseCommandId() const {
    if(commandDefinition.response.has_value()) {
        return commandDefinition.response.value();
    }else{
        return zcl::COMMANDSINFO.at("defaultRsp").ID; // "defaultRsp" 를 응답으로 사용.
    }
}

void ZCLFrame::createRequestHeader() {
    // header 는 3~5 byte 데이터를 사용함.
    // 1) 1 byte: Frame control field
        // 0-1 bit: Frame type
        // 2 bit: Manufacturer specific
        // 3 bit: Direction
        // 4 bit: Disable default response
        // 5-7 bit: Reserved
    zclFrameHeader.push_back((frameType & 0x03) | (manufacturerSpecific << 2) | (direction & 0x01 << 3) | (disableDefaultResponse << 4));


    // 2) 0 or 2 byte : Manufacturer code. 0byte가 될 수도 있음.
        // TODO : manufacturerSpecific 가 true 인 경우 사용 false 이면 비워둠

    // 3) 1 byte : Transaction sequence number
    zclFrameHeader.push_back(transactionSequenceNumber);

    // 4) 1 byte : Command identifier
    zclFrameHeader.push_back(commandIdentifier);
}

void ZCLFrame::createRequestPayload() {
    zcl::ParseStrategy parseStrategy = commandDefinition.parseStrategy;
    std::vector<zcl::Parameter> parameters = commandDefinition.parameters;
    if(parseStrategy == zcl::ParseStrategy::REPETITIVE) {
        uint8_t offset = 0;
        while(offset < requestData.size()) {
            for(zcl::Parameter param : parameters) {
                uint8_t length = getZclDataTypeLength(param.type);
                std::vector<uint8_t> value = std::vector<uint8_t>(requestData.begin() + offset, requestData.begin() + offset + length);
                value = utils::convertToLittleEndian(value, zstack::ParameterType::VECTOR_REVERSE);
                zclFramePayload.insert(zclFramePayload.end(), value.begin(), value.end());
                offset += length;
            }
        }
    }
}

uint8_t ZCLFrame::getZclDataTypeLength(zcl::DataType dataType) const {
    switch(dataType) {
        case zcl::DataType::DATA8: return 1;
        case zcl::DataType::DATA16: return 2;
        case zcl::DataType::DATA24: return 3;
        case zcl::DataType::DATA32: return 4;
        case zcl::DataType::DATA40: return 5;
        case zcl::DataType::DATA48: return 6;
        case zcl::DataType::DATA56: return 7;
        case zcl::DataType::DATA64: return 8;
        case zcl::DataType::BOOLEAN: return 1;
        case zcl::DataType::BITMAP8: return 1;
        case zcl::DataType::BITMAP16: return 2;
        case zcl::DataType::BITMAP24: return 3;
        case zcl::DataType::BITMAP32: return 4;
        case zcl::DataType::BITMAP40: return 5;
        case zcl::DataType::BITMAP48: return 6;
        case zcl::DataType::BITMAP56: return 7;
        case zcl::DataType::BITMAP64: return 8;
        case zcl::DataType::UINT8: return 1;
        case zcl::DataType::UINT16: return 2;
        case zcl::DataType::UINT24: return 3;
        case zcl::DataType::UINT32: return 4;
        case zcl::DataType::UINT40: return 5;
        case zcl::DataType::UINT48: return 6;
        case zcl::DataType::UINT56: return 7;
        case zcl::DataType::UINT64: return 8;
        case zcl::DataType::INT8: return 1;
        case zcl::DataType::INT16: return 2;
        case zcl::DataType::INT24: return 3;
        case zcl::DataType::INT32: return 4;
        case zcl::DataType::INT40: return 5;
        case zcl::DataType::INT48: return 6;
        case zcl::DataType::INT56: return 7;
        case zcl::DataType::INT64: return 8;
        case zcl::DataType::ENUM8: return 1;
        case zcl::DataType::ENUM16: return 2;
        case zcl::DataType::SEMI_PREC: return 2;
        case zcl::DataType::SINGLE_PREC: return 4;
        case zcl::DataType::DOUBLE_PREC: return 8;
        default: throw std::runtime_error("EndPoint::getZclDataTypeLength - Invalid data type");
    }
}
