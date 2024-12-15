#include "controller/device/EndPoint.h"

uint8_t EndPoint::transactionSequenceNumber = 0;
std::mutex EndPoint::transactionSequenceMutex;

EndPoint::EndPoint(ZigbeeAdapter* adapter, uint8_t id, uint16_t deviceNetworkAddress, uint64_t deviceIeeeAddress)
    : adapter(adapter), ID(id), deviceNetworkAddress(deviceNetworkAddress), deviceIeeeAddress(deviceIeeeAddress) {
    deviceID = 0;
    inputClusters = std::vector<uint16_t>();
    outputClusters = std::vector<uint16_t>();
    clusters = std::map<std::string, std::map<std::string, std::string>>();
    binds = std::vector<ep::BindInternal>();
    configuredReportings = std::vector<ep::ConfiguredReportingInternal>();
    meta = std::map<std::string, std::string>();
    pendingRequests = std::queue<int>();
}

void EndPoint::updateSimpleDescriptor() {
    //"simpleDescReq" 요청은 "simpleDescRsp" 응답을 받는다.
    MTResponse response = adapter->requestZDO("simpleDescReq", DataBuilder().add(deviceNetworkAddress).add(deviceNetworkAddress).add(ID).build());
    if(response.isValid() && response.getDataUint8("status") == 0) {
        this->profileID = response.getDataUint16("profileid");
        this->deviceID = response.getDataUint16("deviceid");
        this->inputClusters = response.getDataListUint16("inclusterlist");
        this->outputClusters = response.getDataListUint16("outclusterlist");
        LOG("profileID: %s, deviceID: %s, inputClusters: %s, outputClusters: %s", std::to_string(profileID), std::to_string(deviceID), utils::hex16String(inputClusters), utils::hex16String(outputClusters));
    }else{
        throw std::runtime_error("EndPoint::updateSimpleDescriptor - Failed to request simple descriptor");
    }
}

bool EndPoint::isSupportInputCluster(std::string clusterName) {
    return std::find(inputClusters.begin(), inputClusters.end(), zcl::cluster::CLUSTERS.at(clusterName).ID) != inputClusters.end();
}

void EndPoint::readAttributes(std::string clusterName, std::vector<std::string> attributeNames) {
    uint16_t clusterID = zcl::cluster::CLUSTERS.at(clusterName).ID;
    DataBuilder attributeIDs;
    for(std::string attributeName : attributeNames) {
        attributeIDs.add(zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).ID);
    }
    std::vector<uint8_t> command = createZclCommand("read", attributeIDs.build());

    // MTResponse readResponse = adapter
    
}

std::vector<uint8_t> EndPoint::createZclHeader(std::string commandName, zcl::frame::Type frameType, bool manufacturerSpecific, zcl::frame::Direction direction, bool disableDefaultResponse) {
    // header 는 3~5 byte 데이터를 사용함.
    std::vector<uint8_t> header;

    // 1) 1 byte: Frame control field
        // 0-1 bit: Frame type
        // 2 bit: Manufacturer specific
        // 3 bit: Direction
        // 4 bit: Disable default response
        // 5-7 bit: Reserved
    header.push_back((frameType << 6) | (manufacturerSpecific << 5) | (direction << 3) | (disableDefaultResponse << 4));


    // 2) 0~2 byte : Manufacturer code. 0byte가 될 수도 있음.
        // TODO : manufacturerSpecific 가 true 인 경우 사용 false 이면 비워둠

    // 3) 1 byte : Transaction sequence number
    header.push_back(getNextTransactionSequenceNumber());

    // 4) 1 byte : Command identifier
    uint8_t commandIdentifier = zcl::COMMANDSINFO.at(commandName).ID;
    header.push_back(commandIdentifier);
    return header;
}

std::vector<uint8_t> EndPoint::createZclCommand(std::string commandName, std::vector<uint8_t> data) {
    std::vector<uint8_t> header = createZclHeader(commandName);
    std::vector<uint8_t> payload = createZclPayload(commandName, data);
    std::vector<uint8_t> command;
    command.insert(command.end(), header.begin(), header.end());
    command.insert(command.end(), payload.begin(), payload.end());
    return command;
}

std::vector<uint8_t> EndPoint::createZclPayload(std::string commandName, std::vector<uint8_t> data) {
    std::vector<uint8_t> payload;
    zcl::ParseStrategy parseStrategy = zcl::COMMANDSINFO.at(commandName).parseStrategy;
    std::vector<zcl::Parameter> parameters = zcl::COMMANDSINFO.at(commandName).parameters;
    if(parseStrategy == zcl::ParseStrategy::REPETITIVE) {
        uint8_t offset = 0;
        while(offset < data.size()) {
            for(zcl::Parameter param : parameters) {
                uint8_t length = getZclDataTypeLength(param.type);
                std::vector<uint8_t> value = std::vector<uint8_t>(data.begin() + offset, data.begin() + offset + length);
                value = utils::convertToLittleEndian(value, zstack::ParameterType::VECTOR_REVERSE);
                payload.insert(payload.end(), value.begin(), value.end());
                offset += length;
            }
        }
    }
    return payload;
}

uint8_t EndPoint::getZclDataTypeLength(zcl::DataType dataType) {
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