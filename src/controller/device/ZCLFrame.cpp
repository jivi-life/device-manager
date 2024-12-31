#include "controller/device/ZCLFrame.h"

// zcl::cluster::GLOBALCOMMANDS 에서 정의된 명령어 정보를 사용하여 ZCLFrame을 생성하는 클래스.
// Device로 요청할때(Client to Server), Device로부터 응답을 받을때(Server to Client) 모두 사용한다.

uint8_t ZCLFrame::zclFrameTransactionId = 0;
std::mutex ZCLFrame::zclFrameTransactionIdMutex;

ZCLFrame::ZCLFrame() {
    // ZCLFrameResponse 생성자에서 사용하기 위해 기본 생성자.
    isValidData = false;
}

// Client to Server
ZCLFrame::ZCLFrame(std::string clusterName, std::string commandName, zcl::frame::Type frameType, zcl::frame::Direction direction, std::vector<uint8_t> data, zcl::requestZclOption option)
: commandName(commandName)
, frameType(frameType)
, direction(direction)
, requestData(data)
{
    // Vaild data check.
    if(frameType == zcl::frame::Type::GLOBAL){
        // 모든 Cluster 에 사용하는 command.
        if(zcl::cluster::GLOBALCOMMANDS.find(commandName) == zcl::cluster::GLOBALCOMMANDS.end()) {
            isValidData = false;
            LOG("Invalid command name");
            return;
        }

        // commandDefinition 설정.
        this->commandDefinition = zcl::cluster::GLOBALCOMMANDS.at(commandName);
    }else if(frameType == zcl::frame::Type::SPECIFIC){
        // 특정 Cluster 에 사용하는 command.
        if(zcl::cluster::CLUSTERS.find(clusterName) == zcl::cluster::CLUSTERS.end()) {
            isValidData = false;
            LOG("Invalid cluster name");
            return;
        }

        try{
            // 요청 방향에 따라 commandDefinition 설정.
            if(direction == zcl::frame::Direction::CLIENT_TO_SERVER){
                this->commandDefinition = zcl::cluster::CLUSTERS.at(clusterName).commands.at(commandName);
            }else{
                this->commandDefinition = zcl::cluster::CLUSTERS.at(clusterName).commandsResponse.at(commandName);
            }
        }catch(const std::exception& e){
            LOG("Invalid command name");
            isValidData = false;
            return;
        }

        // cluster 제조사 코드 설정. (optional이라 없으면 nullopt임)
        this->manufacturerCode = zcl::cluster::CLUSTERS.at(clusterName).manufacturerCode;
    }

    // manufacturerSpecific 설정.
    if(this->manufacturerCode.has_value()) {
        this->manufacturerSpecific = true;
    }else {
        this->manufacturerSpecific = false;
    }

    // disableDefaultResponse 설정.
    this->disableDefaultResponse = option.disableDefaultResponse;

    // transactionSequenceNumber 설정.
    if(option.frameTransactionNumber.has_value()){
        this->transactionSequenceNumber = option.frameTransactionNumber.value();
    }else{
        this->transactionSequenceNumber = getNextZclFrameTransactionId();
    }

    // commandIdentifier 설정.
    this->commandIdentifier = commandDefinition.ID;

    createRequestHeader();
    createRequestPayload();

    LOG("FOR TEST : command=%s(%d), frameType:%d, direction:%d, disableDefaultResponse:%d, manufacturerSpecific:%d, transactionSequenceNumber:%d, zclFramePayload:%s",commandName.c_str(), commandIdentifier, frameType, direction, disableDefaultResponse, manufacturerSpecific, transactionSequenceNumber, utils::hexString(zclFramePayload).c_str());
}

bool ZCLFrame::isValid() const {
    return isValidData;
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

std::string ZCLFrame::getCommandName() const {
    return commandName;
}

bool ZCLFrame::hasResponse() const {
    return commandDefinition.response.has_value();
}

// Request 할때만 사용. Request의 Response command가 있는지 확인하고 그 command의 ID를 반환.
uint8_t ZCLFrame::getResponseCommandId() const {
    if(commandDefinition.response.has_value()) {
        return commandDefinition.response.value();
    }else{
        return zcl::cluster::GLOBALCOMMANDS.at("defaultRsp").ID; // "defaultRsp" 를 응답으로 사용.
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
    zclFrameHeader.push_back((frameType & 0x03) | (manufacturerSpecific << 2) | (direction?8:0) | (disableDefaultResponse << 4));


    // 2) 0 or 2 byte : Manufacturer code. 0byte가 될 수도 있음.
    if(manufacturerSpecific && manufacturerCode.has_value()) {
        zclFrameHeader.push_back(manufacturerCode.value() & 0xFF);
        zclFrameHeader.push_back((manufacturerCode.value() >> 8) & 0xFF);
    }

    // 3) 1 byte : Transaction sequence number
    zclFrameHeader.push_back(transactionSequenceNumber);

    // 4) 1 byte : Command identifier
    zclFrameHeader.push_back(commandIdentifier);
}

void ZCLFrame::createRequestPayload() {
    if(commandDefinition.parseStrategy.has_value() && commandDefinition.parseStrategy.value() == zcl::cluster::ParseStrategy::REPETITIVE) { // Global command 인 경우 + 파싱 전략이 REPETITIVE 인 경우
        std::vector<zcl::cluster::Parameter> parameters = commandDefinition.parameters;
        uint16_t offset = 0;
        while(offset < requestData.size()) {
            for(zcl::cluster::Parameter param : parameters) {
                uint16_t length = getZclDataTypeLength(param.type);
                std::vector<uint8_t> value = std::vector<uint8_t>(requestData.begin() + offset, requestData.begin() + offset + length);
                value = utils::convertToLittleEndian(value);
                zclFramePayload.insert(zclFramePayload.end(), value.begin(), value.end());
                offset += length;
            }
        }
    }else {
        // 파싱 전략이 없는 경우(Specific command 인 경우). 반복 없음.
        std::vector<zcl::cluster::Parameter> parameters = commandDefinition.parameters;
        uint16_t offset = 0;
        for(zcl::cluster::Parameter param : parameters) {
            uint16_t length = getZclDataTypeLength(param.type);
            std::vector<uint8_t> value = std::vector<uint8_t>(requestData.begin() + offset, requestData.begin() + offset + length);
            value = utils::convertToLittleEndian(value);
            zclFramePayload.insert(zclFramePayload.end(), value.begin(), value.end());
            offset += length;
        }
    }
}

uint16_t ZCLFrame::getZclDataTypeLength(zcl::DataType dataType) const {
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

        // composite types
        case zcl::DataType::OCTET_STR: return 0;  // length=0x00-0xFE
        case zcl::DataType::CHAR_STR: return 0;   // length=0x00-0xFE
        case zcl::DataType::LONG_OCTET_STR: return 0; // length=0x0000-0xFFFE
        case zcl::DataType::LONG_CHAR_STR: return 0;  // length=0x0000-0xFFFE
        case zcl::DataType::ARRAY: return 0;      // length=variable
        case zcl::DataType::STRUCT: return 0;     // length=variable
        case zcl::DataType::SET: return 0;        // length=variable
        case zcl::DataType::BAG: return 0;        // length=variable

        // special types
        case zcl::DataType::TOD: return 4;        // length=4
        case zcl::DataType::DATE: return 4;       // length=4
        case zcl::DataType::UTC: return 4;        // length=4
        case zcl::DataType::CLUSTER_ID: return 2; // length=2
        case zcl::DataType::ATTR_ID: return 2;    // length=2
        case zcl::DataType::BAC_OID: return 4;    // length=4
        case zcl::DataType::IEEE_ADDR: return 8;  // length=8
        case zcl::DataType::SEC_KEY: return 16;   // length=16

        // list types
        case zcl::DataType::NO_DATA: return 0;
        case zcl::DataType::USE_PREVIOUS_DATA_TYPE: return 0;
        case zcl::DataType::LIST_UINT8: return 0;
        case zcl::DataType::LIST_UINT16: return 0;
        case zcl::DataType::LIST_UINT24: return 0;
        case zcl::DataType::LIST_UINT32: return 0;
        case zcl::DataType::LIST_ZONEINFO: return 0;
        case zcl::DataType::EXTENSION_FIELD_SETS: return 0;
        case zcl::DataType::LIST_THERMO_TRANSITIONS: return 0;
        case zcl::DataType::BUFFER: return 0;
        case zcl::DataType::GDP_FRAME: return 0;
        case zcl::DataType::STRUCTURED_SELECTOR: return 0;
        case zcl::DataType::LIST_TUYA_DATAPOINT_VALUES: return 0;
        case zcl::DataType::LIST_MIBOXER_ZONES: return 0;
        case zcl::DataType::BIG_ENDIAN_UINT24: return 3;
        case zcl::DataType::MI_STRUCT: return 0;
        case zcl::DataType::UNKNOWN: return 0;

        default: throw std::runtime_error("EndPoint::getZclDataTypeLength - Invalid data type");
    }
}

std::string ZCLFrame::toString() const {
    std::string result = "";
    result += "frameType=" + std::to_string(frameType) + ", ";
    result += "direction=" + std::to_string(direction) + ", ";
    result += "disableDefaultResponse=" + std::to_string(disableDefaultResponse) + ", ";
    if(manufacturerSpecific && manufacturerCode.has_value()) result += "manufacturerCode=" + std::to_string(manufacturerCode.value()) + ", ";
    result += "transactionSequenceNumber=" + std::to_string(transactionSequenceNumber) + ", ";
    result += "command=" + commandName + "(" + std::to_string(commandIdentifier) + "), ";
    result += "zclFramePayload=" + utils::hexString(zclFramePayload) + ", ";
    return result;
}

bool ZCLFrame::isNeedLE(uint8_t dataType) const {
    return isNeedLE(static_cast<zcl::DataType>(dataType));
}
bool ZCLFrame::isNeedLE(zcl::DataType dataType) const {
    if(dataType == zcl::DataType::CHAR_STR
    || dataType == zcl::DataType::OCTET_STR
    || dataType == zcl::DataType::LONG_CHAR_STR
    || dataType == zcl::DataType::LONG_OCTET_STR
    || dataType == zcl::DataType::ARRAY
    || dataType == zcl::DataType::STRUCT
    || dataType == zcl::DataType::SET
    || dataType == zcl::DataType::BAG) return false;
    return true;
}