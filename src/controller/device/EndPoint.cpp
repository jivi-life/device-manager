#include "controller/device/EndPoint.h"

EndPoint::EndPoint(ZigbeeAdapter* adapter, uint8_t id, uint16_t deviceNetworkAddress, uint64_t deviceIeeeAddress, std::optional<uint16_t> manufacturerID)
    : adapter(adapter), endpointID(id), deviceNetworkAddress(deviceNetworkAddress), deviceIeeeAddress(deviceIeeeAddress), manufacturerID(manufacturerID) {
    deviceDescriptionID = 0;
    inputClusters = std::vector<uint16_t>();
    outputClusters = std::vector<uint16_t>();
    binds = std::vector<ep::BindData>();
    configuredReportings = std::vector<ep::ConfiguredReportingInternal>();
    meta = json::object();
    pendingRequests = std::queue<int>();
}

uint8_t EndPoint::getEndpointID() const {
    return endpointID;
}

void EndPoint::updateSimpleDescriptor() {
    //"simpleDescReq" 요청은 "simpleDescRsp" 응답을 받는다.
    MTResponse response = adapter->requestZDO("simpleDescReq", DataBuilder().add(deviceNetworkAddress).add(deviceNetworkAddress).add(endpointID).build());
    if(response.isValid() && response.getDataUint8("status") == 0) {
        this->profileID = response.getDataUint16("profileid");
        this->deviceDescriptionID = response.getDataUint16("deviceid");
        this->inputClusters = response.getDataListUint16("inclusterlist");
        this->outputClusters = response.getDataListUint16("outclusterlist");
        LOG("profileID: %d, deviceDescriptionID: %d, inputClusters: %s, outputClusters: %s", profileID, deviceDescriptionID, utils::hex16String(inputClusters).c_str(), utils::hex16String(outputClusters).c_str());
    }else{
        WARN("EndPoint::updateSimpleDescriptor - Failed to request simple descriptor");
    }
}

bool EndPoint::isSupportInputCluster(std::string clusterName) {
    return std::find(inputClusters.begin(), inputClusters.end(), zcl::cluster::CLUSTERS.at(clusterName).ID) != inputClusters.end();
}

ZCLFrameResponse EndPoint::readAttribute(std::string clusterName, std::string attributeName) {
    return readAttribute(clusterName, zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).ID);
}
// Cluster attribute read 는 여러개의 attribute를 하나의 요청으로 읽어올 수도 있으나 수신데이터의 처리가 어렵기에 하나씩 읽는 방식을 사용한다.
ZCLFrameResponse EndPoint::readAttribute(std::string clusterName, uint16_t attributeId) {
    try{
        MTResponse readResponse = requestZcl(clusterName, "read", zcl::frame::Type::GLOBAL, zcl::frame::Direction::CLIENT_TO_SERVER, DataBuilder().add(attributeId).build());
        if(readResponse.isValid()){
            ZCLFrameResponse readZclFrameResponse(readResponse.getDataBuffer("data"));
            return readZclFrameResponse;
        }else{
            throw std::runtime_error("Failed to read attribute");
        }
    }catch(const std::exception& e){
        ERROR("Failed. %s(%d). %s", clusterName.c_str(), attributeId, e.what());
        throw;
    }
}

// requestZcl은 EndPoint cluster에 zclCommand를 보내는 메소드.
// ZCL 프레임 요청 => AF-dataRequest 요청 => AF-incomingMsg 응답
MTResponse EndPoint::requestZcl(std::string clusterName, std::string commandName, zcl::frame::Type frameType, zcl::frame::Direction direction, std::vector<uint8_t> zclFramePayload, zcl::requestZclOption option) {
    try{
        ZCLFrame zclCommand(clusterName, commandName, frameType, direction, zclFramePayload, option);
        if(zclCommand.isValid()){
            return adapter->sendZclFrameToEndpoint(deviceNetworkAddress, endpointID, 0, zcl::cluster::CLUSTERS.at(clusterName).ID, zclCommand);
        }else{
            ERROR("Invalid ZCLFrame: %s %s %d %d %s", clusterName.c_str(), commandName.c_str(), static_cast<int>(frameType), static_cast<int>(direction), utils::hexString(zclFramePayload).c_str());
            throw std::runtime_error("Invalid ZCLFrame");
        }
    }catch(const std::exception& e){
        ERROR("Failed to request ZCLFrame. %s", e.what());
        return MTResponse();
    }
}

void EndPoint::readGenBasic() {
    const zcl::cluster::ClusterDefinition& targetCluster = zcl::cluster::CLUSTERS.at("genBasic");
    const std::vector<std::string> attributeNames = {"modelId", "manufacturerName", "appVersion", "zclVersion", "powerSource", "stackVersion", "dateCode", "swBuildId", "hwVersion"};
    for(const std::string& attributeName : attributeNames) {
        uint16_t targetAttrId = targetCluster.attributes.at(attributeName).ID;
        try{
            ZCLFrameResponse res = readAttribute("genBasic", targetAttrId);
            for(std::map<std::string, std::vector<uint8_t>> paramMap : res.getParsedPayload_global()) {
                // "readRsp" 응답임.
                uint16_t attrId = utils::toUint16(paramMap.at("attrId"));
                uint8_t status = paramMap.at("status")[0];
                if(status == zcl::Status::SUCCESS){
                    uint8_t dataType = paramMap.at("dataType")[0];
                    std::vector<uint8_t> attrData = paramMap.at("attrData");
                    updateClusterAttribute("genBasic", attrId, attrData);
                }else{
                    continue;
                }
            }
        }catch(const std::exception& e){
            ERROR("Failed to read attribute %s. %s", attributeName.c_str(), e.what());
        }
    }
}

void EndPoint::updateClusterAttribute(uint16_t clusterId, uint16_t attributeId, std::vector<uint8_t> attributeData) {
    updateClusterAttribute(getClusterName(clusterId), getAttributeName(clusterId, attributeId), attributeData);
}
void EndPoint::updateClusterAttribute(std::string clusterName, uint16_t attributeId, std::vector<uint8_t> attributeData) {
    updateClusterAttribute(clusterName, getAttributeName(clusterName, attributeId), attributeData);
}
void EndPoint::updateClusterAttribute(uint16_t clusterId, std::string attributeName, std::vector<uint8_t> attributeData) {
    updateClusterAttribute(getClusterName(clusterId), attributeName, attributeData);
}
void EndPoint::updateClusterAttribute(std::string clusterName, std::string attributeName, std::vector<uint8_t> attributeData) {
    if (clusters.find(clusterName) == clusters.end()) {
        clusters[clusterName] = std::map<std::string, zcl::cluster::SavedAttribute>();
    }
    if (clusters[clusterName].find(attributeName) == clusters[clusterName].end()) {
        clusters[clusterName][attributeName] = zcl::cluster::SavedAttribute{zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).ID, attributeData};
    }else{
        clusters[clusterName][attributeName].attrId = zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).ID;
        clusters[clusterName][attributeName].data = attributeData;
    }
}

json EndPoint::getClusterDataToJson() const {
    json clusterData;
    for(const auto& [clusterName, attributes] : clusters){
        clusterData[clusterName] = json::object();
        for(const auto& [attributeName, attribute] : attributes){
            clusterData[clusterName][attributeName] = getAttributeDataJson(clusterName, attributeName);
        }
    }
    return clusterData;
}

void EndPoint::setJsonToClusterData(json clusterJson) {
    for(const auto& [clusterName, attributes] : clusterJson.items()){
        for(const auto& [attributeName, attributeJsonData] : attributes.items()){
            std::vector<uint8_t> attributeData = getJsonToAttributeData(clusterName, attributeName, attributeJsonData);
            updateClusterAttribute(clusterName, attributeName, attributeData);
        }
    }
}

json EndPoint::getAttributeDataJson(std::string clusterName, std::string attributeName) const {
    std::vector<uint8_t> attributeData = getAttributeRawData(clusterName, attributeName);
    zcl::DataType attributeDataType = zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).type;
    json convertedData;
    switch (attributeDataType) {
        case zcl::DataType::NO_DATA:
            // No data to process
            break;
        
        case zcl::DataType::ENUM8:
        case zcl::DataType::BITMAP8:
        case zcl::DataType::DATA8:
        case zcl::DataType::UINT8: {
            if (attributeData.size() >= 1) {
                convertedData = static_cast<uint8_t>(attributeData[0]);
            }
            break;
        }

        case zcl::DataType::ENUM16:
        case zcl::DataType::BITMAP16:
        case zcl::DataType::DATA16:
        case zcl::DataType::UINT16: {
            if (attributeData.size() >= 2) {
                convertedData = static_cast<uint16_t>((attributeData[0] << 8) | attributeData[1]);
            }
            break;
        }
        case zcl::DataType::BITMAP24:
        case zcl::DataType::DATA24:
        case zcl::DataType::UINT24: {
            if (attributeData.size() >= 3) {
                convertedData = static_cast<uint32_t>((attributeData[0] << 16) | (attributeData[1] << 8) | attributeData[2]);
            }
            break;
        }
        case zcl::DataType::BITMAP32:
        case zcl::DataType::DATA32:
        case zcl::DataType::UINT32: {
            if (attributeData.size() >= 4) {
                convertedData = static_cast<uint32_t>((attributeData[0] << 24) | (attributeData[1] << 16) |
                                                        (attributeData[2] << 8) | attributeData[3]);
            }
            break;
        }
        case zcl::DataType::BITMAP64:
        case zcl::DataType::DATA64:
        case zcl::DataType::UINT64: {
            if (attributeData.size() >= 8) {
                uint64_t value = 0;
                for (int i = 0; i < 8; ++i) {
                    value |= static_cast<uint64_t>(attributeData[i]) << ((7-i) * 8);
                }
                convertedData = value;
            }
            break;
        }

        case zcl::DataType::BOOLEAN: {
            if (attributeData.size() >= 1) {
                convertedData = (attributeData[0] != 0);
            }
            break;
        }

        case zcl::DataType::INT8: {
            if (attributeData.size() >= 1) {
                convertedData = static_cast<int8_t>(attributeData[0]);
            }
            break;
        }

        case zcl::DataType::INT16: {
            if (attributeData.size() >= 2) {
                convertedData = static_cast<int16_t>((attributeData[0] << 8) | attributeData[1]);
            }
            break;
        }

        case zcl::DataType::INT24: {
            if (attributeData.size() >= 3) {
                convertedData = static_cast<int32_t>((attributeData[0] << 16) | (attributeData[1] << 8) | attributeData[2]);
            }
            break;
        }

        case zcl::DataType::INT32: {
            if (attributeData.size() >= 4) {
                convertedData = static_cast<int32_t>((attributeData[0] << 24) | (attributeData[1] << 16) |
                                                        (attributeData[2] << 8) | attributeData[3]);
            }
            break;
        }

        case zcl::DataType::INT64: {
            if (attributeData.size() >= 8) {
                int64_t value = 0;
                for (int i = 0; i < 8; ++i) {
                    value |= static_cast<int64_t>(attributeData[i]) << ((7-i) * 8);
                }
                convertedData = value;
            }
            break;
        }

        case zcl::DataType::SEMI_PREC:
            // Semi-precision floating-point not implemented
            break;

        case zcl::DataType::SINGLE_PREC:
            // Single-precision floating-point not implemented
            break;

        case zcl::DataType::DOUBLE_PREC:
            // Double-precision floating-point not implemented
            break;

        case zcl::DataType::CHAR_STR:
        case zcl::DataType::LONG_CHAR_STR: {
            if (attributeData.size() > 0) {
                convertedData = std::string(attributeData.begin(), attributeData.end());
            }
            break;
        }

        case zcl::DataType::OCTET_STR:
        case zcl::DataType::LONG_OCTET_STR: {
            if (attributeData.size() > 0) {
                convertedData = nlohmann::json::binary(std::vector<uint8_t>(attributeData.begin(), attributeData.end()));
            }
            break;
        }

        case zcl::DataType::ARRAY:
            // Array type not implemented
            break;

        case zcl::DataType::STRUCT:
            // Struct type not implemented
            break;

        case zcl::DataType::SET:
            // Set type not implemented
            break;

        case zcl::DataType::BAG:
            // Bag type not implemented
            break;

        default:
            // Unknown data type
            break;
    }

    if(convertedData.is_null()){
        convertedData = "TypeError("+std::to_string(attributeDataType)+")";
        // LOG("ERROR - Failed to convert attribute data to json. clusterName: %s, attributeName: %s, attributeData: %s", clusterName.c_str(), attributeName.c_str(), utils::hexString(attributeData).c_str());
    }
    return convertedData;
}

std::vector<uint8_t> EndPoint::getJsonToAttributeData(std::string clusterName, std::string attributeName, json attributeJsonData) const {
    zcl::DataType attributeDataType = zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).type;
    std::vector<uint8_t> convertedData;
    switch (attributeDataType) {
        case zcl::DataType::NO_DATA:
            // No data to process
            break;
        
        case zcl::DataType::ENUM8:
        case zcl::DataType::BITMAP8:
        case zcl::DataType::DATA8:
        case zcl::DataType::UINT8: {
            if (attributeJsonData.is_number()) {
                convertedData.push_back(attributeJsonData.get<uint8_t>());
            }
            break;
        }

        case zcl::DataType::ENUM16:
        case zcl::DataType::BITMAP16:
        case zcl::DataType::DATA16:
        case zcl::DataType::UINT16: {
            if (attributeJsonData.is_number()) {
                convertedData.push_back(static_cast<uint8_t>(attributeJsonData.get<uint16_t>() >> 8));
                convertedData.push_back(static_cast<uint8_t>(attributeJsonData.get<uint16_t>() & 0xFF));
            }
            break;
        }
        case zcl::DataType::BITMAP24:
        case zcl::DataType::DATA24:
        case zcl::DataType::UINT24: {
            if (attributeJsonData.is_number()) {
                uint32_t value = attributeJsonData.get<uint32_t>();
                convertedData.push_back(static_cast<uint8_t>(value >> 16));
                convertedData.push_back(static_cast<uint8_t>(value >> 8));
                convertedData.push_back(static_cast<uint8_t>(value & 0xFF));
            }
            break;
        }
        case zcl::DataType::BITMAP32:
        case zcl::DataType::DATA32:
        case zcl::DataType::UINT32: {
            if (attributeJsonData.is_number()) {
                uint32_t value = attributeJsonData.get<uint32_t>();
                convertedData.push_back(static_cast<uint8_t>(value >> 24));
                convertedData.push_back(static_cast<uint8_t>(value >> 16));
                convertedData.push_back(static_cast<uint8_t>(value >> 8));
                convertedData.push_back(static_cast<uint8_t>(value & 0xFF));
            }
            break;
        }
        case zcl::DataType::BITMAP64:
        case zcl::DataType::DATA64:
        case zcl::DataType::UINT64: {
            if (attributeJsonData.is_number()) {
                uint64_t value = attributeJsonData.get<uint64_t>();
                for (int i = 0; i < 8; ++i) {
                    convertedData.push_back(static_cast<uint8_t>(value >> ((7-i) * 8)));
                }
            }
            break;
        }

        case zcl::DataType::BOOLEAN: {
            if (attributeJsonData.is_boolean()) {
                bool value = attributeJsonData.get<bool>();
                convertedData.push_back(value?0x01:0x00);
            }
            break;
        }

        case zcl::DataType::INT8: {
            if (attributeJsonData.is_number()) {
                convertedData.push_back(static_cast<uint8_t>(attributeJsonData.get<int8_t>()));
            }
            break;
        }

        case zcl::DataType::INT16: {
            if (attributeJsonData.is_number()) {
                convertedData.push_back(static_cast<uint8_t>(attributeJsonData.get<int16_t>() >> 8));
                convertedData.push_back(static_cast<uint8_t>(attributeJsonData.get<int16_t>() & 0xFF));
            }
            break;
        }

        case zcl::DataType::INT24: {
            if (attributeJsonData.is_number()) {
                int32_t value = attributeJsonData.get<int32_t>();
                convertedData.push_back(static_cast<uint8_t>(value >> 16));
                convertedData.push_back(static_cast<uint8_t>(value >> 8));
                convertedData.push_back(static_cast<uint8_t>(value & 0xFF));
            }
            break;
        }

        case zcl::DataType::INT32: {
            if (attributeJsonData.is_number()) {
                int32_t value = attributeJsonData.get<int32_t>();
                convertedData.push_back(static_cast<uint8_t>(value >> 24));
                convertedData.push_back(static_cast<uint8_t>(value >> 16));
                convertedData.push_back(static_cast<uint8_t>(value >> 8));
                convertedData.push_back(static_cast<uint8_t>(value & 0xFF));
            }
            break;
        }

        case zcl::DataType::INT64: {
            if (attributeJsonData.is_number()) {
                int64_t value = attributeJsonData.get<int64_t>();
                for (int i = 0; i < 8; ++i) {
                    convertedData.push_back(static_cast<uint8_t>(value >> ((7-i) * 8)));
                }
            }
            break;
        }

        case zcl::DataType::SEMI_PREC:
            // Semi-precision floating-point not implemented
            break;

        case zcl::DataType::SINGLE_PREC:
            // Single-precision floating-point not implemented
            break;

        case zcl::DataType::DOUBLE_PREC:
            // Double-precision floating-point not implemented
            break;

        case zcl::DataType::CHAR_STR:
        case zcl::DataType::LONG_CHAR_STR: {
            if (attributeJsonData.is_string()) {
                std::string value = attributeJsonData.get<std::string>();
                convertedData = std::vector<uint8_t>(value.begin(), value.end());
            }
            break;
        }

        case zcl::DataType::OCTET_STR:
        case zcl::DataType::LONG_OCTET_STR: {
            if (attributeJsonData.is_binary()) {
                std::string value = attributeJsonData.get<std::string>();
                convertedData = std::vector<uint8_t>(value.begin(), value.end());
            }
            break;
        }

        case zcl::DataType::ARRAY:
            // Array type not implemented
            break;

        case zcl::DataType::STRUCT:
            // Struct type not implemented
            break;

        case zcl::DataType::SET:
            // Set type not implemented
            break;

        case zcl::DataType::BAG:
            // Bag type not implemented
            break;

        default:
            // Unknown data type
            break;
    }

    if(convertedData.empty()){
        ERROR("Failed to convert attribute json to data. clusterName: %s, attributeName: %s, attributeData: %s", clusterName.c_str(), attributeName.c_str(), attributeJsonData.dump().c_str());
    }
    return convertedData;
}

std::string EndPoint::getClusterName(uint16_t clusterId) {
    for(const auto& [key, value] : zcl::cluster::CLUSTERS){
        if(value.ID == clusterId){
            return key;
        }
    }
    ERROR("Cluster not found. (%d)", clusterId);
    return "";
}

std::string EndPoint::getAttributeName(uint16_t clusterId, uint16_t attributeId) {
    return getAttributeName(getClusterName(clusterId), attributeId);
}

std::string EndPoint::getAttributeName(std::string clusterName, uint16_t attributeId) {
    for(const auto& [key, value] : zcl::cluster::CLUSTERS.at(clusterName).attributes){
        if(value.ID == attributeId){
            return key;
        }
    }
    ERROR("Attribute not found. (%s-%d)", clusterName.c_str(), attributeId);
    return "";
}

// specific cluster command 요청.
MTResponse EndPoint::requestCommand(std::string clusterName, std::string commandName, std::vector<uint8_t> payload, zcl::frame::Direction direction, bool disableDefaultResponse) {
    zcl::requestZclOption option;
    option.disableDefaultResponse = disableDefaultResponse;
    return requestZcl(clusterName, commandName, zcl::frame::Type::SPECIFIC, direction, payload, option);
}

bool EndPoint::hasCluster(std::string clusterName) const {
    return clusters.find(clusterName) != clusters.end();
}

bool EndPoint::hasAttribute(std::string clusterName, std::string attributeName) const {
    if(hasCluster(clusterName)) return clusters.at(clusterName).find(attributeName) != clusters.at(clusterName).end();
    else return false;
}

std::vector<uint8_t> EndPoint::getAttributeRawData(std::string clusterName, std::string attributeName) const {
    if(hasAttribute(clusterName, attributeName)) return clusters.at(clusterName).at(attributeName).data;
    else ERROR("Attribute not found. (%s-%s)", clusterName.c_str(), attributeName.c_str());
    return {};
}

std::map<std::string, std::map<std::string, zcl::cluster::SavedAttribute>> EndPoint::getClusters() const {
    return clusters;
}

void EndPoint::readResponse(std::string clusterName, ZCLFrameResponse readReqZclFrame) {
    // Device로부터 "read" 요청이 온 것으로, "readRsp" 응답을 보내 주어야 함.
    // 현재 EndPoint의 cluster Attirbute 데이터를 보내 주어야 함.
    TEST("clusterName: %s", clusterName.c_str());
    std::map<std::string, zcl::cluster::SavedAttribute> clusterAttrData;
    if(clusterName == "genTime"){
        // 시간 관리 cluster 'genTime' 현재 시간으로 추가.
        // 현재 시스템 시간을 초 단위로 가져오기 (Epoch 기준: 1970년 1월 1일)
        auto now = std::chrono::system_clock::now();
        auto secondsSinceEpoch = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
        // 2000년 1월 1일 00:00:00 UTC의 Epoch Time (1970년 기준: 946684800초)
        constexpr uint32_t epoch2000 = 946684800UL;
        // 2000년 기준으로 경과한 초 계산
        uint32_t secondsSince2000 = static_cast<uint32_t>(secondsSinceEpoch - epoch2000);
        clusterAttrData["time"] = {.attrId = 0, .data = DataBuilder().add(secondsSince2000).build()};
        // TimeStatus[bit]: Master(0), Synchronized(1), MasterZoneDst(2), Superseding(3), Reserved(4-7, default 0).
        // TODO : 인터넷 연결 후 시간 동기화 하면 0x03(Synchronized=true)으로 설정.
        clusterAttrData["timeStatus"] = {.attrId = 1, .data = {0x01}};
        // 한국 UTC+9
        clusterAttrData["timeZone"] = {.attrId = 2, .data = DataBuilder().add(int32_t(9*3600)).build()};
        // localTime = time + timeZone
        clusterAttrData["localTime"] = {.attrId = 7, .data = DataBuilder().add(secondsSince2000 + uint32_t(9*3600)).build()};
        clusterAttrData["lastSetTime"] = {.attrId = 8, .data = DataBuilder().add(secondsSince2000).build()};
        // 24시간 동안 유효
        clusterAttrData["validUntilTime"] = {.attrId = 9, .data = DataBuilder().add(secondsSince2000 + uint32_t(24*60*60)).build()};
    }else if(clusters.find(clusterName) != clusters.end()){
        clusterAttrData = clusters.at(clusterName);
    }else{
        LOG("No cluster found in endpoint(%d) clusterName: %s", this->endpointID, clusterName.c_str());
        return;
    }

    DataBuilder dataBuilder;
    for(std::map<std::string, std::vector<uint8_t>> paramMap : readReqZclFrame.getParsedPayload_global()){
        uint16_t attrId = utils::toUint16(paramMap.at("attrId"));
        std::string attrName = getAttributeName(clusterName, attrId);
        if(clusterAttrData.find(attrName) != clusterAttrData.end()){
            dataBuilder.add(attrId).add(0).add(zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attrName).type).add(clusterAttrData.at(attrName).data);
        }
    }
    MTResponse readResponse = requestZcl(clusterName, "readRsp", zcl::frame::Type::GLOBAL, zcl::frame::Direction::SERVER_TO_CLIENT, dataBuilder.build());
    TEST("readResponse: %s", utils::hexString(readResponse.getData()).c_str());
}

uint8_t EndPoint::getAttrDataUint8(std::string clusterName, std::string attributeName) const {
    return utils::toUint8(getAttributeRawData(clusterName, attributeName));
}
uint16_t EndPoint::getAttrDataUint16(std::string clusterName, std::string attributeName) const {
    return utils::toUint16(getAttributeRawData(clusterName, attributeName));
}
uint32_t EndPoint::getAttrDataUint32(std::string clusterName, std::string attributeName) const {
    return utils::toUint32(getAttributeRawData(clusterName, attributeName));
}
uint64_t EndPoint::getAttrDataUint64(std::string clusterName, std::string attributeName) const {
    return utils::toUint64(getAttributeRawData(clusterName, attributeName));
}
std::string EndPoint::getAttrDataString(std::string clusterName, std::string attributeName) const {
    zcl::DataType attributeDataType = zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).type;
    std::vector<uint8_t> rawData = getAttributeRawData(clusterName, attributeName);
    if(attributeDataType == zcl::DataType::CHAR_STR || attributeDataType == zcl::DataType::OCTET_STR){
        // 1byte length
        if(rawData.size() > 1) {
            return std::string(rawData.begin(), rawData.end());
        } else {
            LOG("ERROR: Attribute data is empty. clusterName: %s, attributeName: %s", clusterName.c_str(), attributeName.c_str());
            return "";
        }
    }else if (attributeDataType == zcl::DataType::LONG_CHAR_STR || attributeDataType == zcl::DataType::LONG_OCTET_STR){
        // 2byte length
        if(rawData.size() > 2) {
            return std::string(rawData.begin(), rawData.end());
        } else {
            LOG("ERROR: Attribute data is empty. clusterName: %s, attributeName: %s", clusterName.c_str(), attributeName.c_str());
            return "";
        }
    }else{
        return std::string(rawData.begin(), rawData.end());
    }
}

uint8_t EndPoint::getDeviceDescriptionID() const {
    return deviceDescriptionID;
}

void EndPoint::defaultResponse(std::string clusterName, std::string commandName, zcl::Status status, zcl::frame::Direction direction, uint8_t frameTransactionNumber){
    // "defaultRsp"
    // {"cmdId", DataType::UINT8},
    // {"statusCode", DataType::UINT8},
    DataBuilder dataBuilder;
    dataBuilder.add(static_cast<uint8_t>(zcl::cluster::GLOBALCOMMANDS.at(commandName).ID)).add(static_cast<uint8_t>(status));
    zcl::requestZclOption option;
    option.frameTransactionNumber = frameTransactionNumber;
    requestZcl(clusterName, "defaultRsp", zcl::frame::Type::GLOBAL, direction, dataBuilder.build(), option);
}   

// 모든 cluster의 Attribute 읽어오기.
void EndPoint::readAllAttributes() {
    // in cluster
    for(uint16_t inputClusterId : inputClusters){
        try{
            std::string inputClusterName = getClusterName(inputClusterId);
            for(const auto& [attrName, value] : zcl::cluster::CLUSTERS.at(inputClusterName).attributes){
                ZCLFrameResponse readRspZclFrame = readAttribute(inputClusterName, value.ID);
                for(std::map<std::string, std::vector<uint8_t>> paramMap : readRspZclFrame.getParsedPayload_global()) {
                    // "readRsp" 응답임.
                    uint8_t status = paramMap.at("status")[0];
                    if(status == zcl::Status::SUCCESS){
                        uint16_t attrId = utils::toUint16(paramMap.at("attrId"));
                        uint8_t dataType = paramMap.at("dataType")[0];
                        std::vector<uint8_t> attrData = paramMap.at("attrData");
                        updateClusterAttribute(inputClusterName, attrId, attrData);
                        TEST("clusterName: %s, attribute: %s(%d), status: %d, dataType: %d, attrData: %s", inputClusterName.c_str(), attrName.c_str(), attrId, status, paramMap.at("dataType")[0], utils::hexString(paramMap.at("attrData")).c_str());
                    }
                }
            }
        }catch(const std::exception& e){
            ERROR("Failed to read clusterId(%d) attributes. error: %s", inputClusterId, e.what());
        }
    }
    // out cluster
    for(uint16_t outputClusterId : outputClusters){
        
    }
}

void EndPoint::bindEndPoint(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId){
    // {"dstaddr", ParameterType::UINT16}, // 디바이스 nwk address
    // {"srcaddr", ParameterType::IEEEADDR}, // 디바이스 ieee address
    // {"srcendpoint", ParameterType::UINT8}, // endpoint id
    // {"clusterid", ParameterType::UINT16}, // 클러스터 id
    // {"dstaddrmode", ParameterType::UINT8},
    // {"dstaddress", ParameterType::IEEEADDR}, // 타겟 디바이스 ieee address
    // {"dstendpoint", ParameterType::UINT8}, // 타겟 endpointId
    
    /* dstAddrMode : 일단 0x03으로 고정. 나중에 필요해지면 입력변수로 받아서 처리하도록 구현하면 됨.
    // 0x00:ADDRESS_NOT_PRESENT, Address Not Present
    // 0x01:GROUP_ADDRESS, Group address
    // 0x02:ADDRESS_16_BIT, Address 16 bit
    // 0x03:ADDRESS_64_BIT, Address 64 bit
    // 0xFF:BROADCAST, Broadcast
    */
    std::vector<uint8_t> bindPayload = DataBuilder()
                                        .add(deviceNetworkAddress)
                                        .add(deviceIeeeAddress)
                                        .add(endpointID)
                                        .add(zcl::cluster::CLUSTERS.at(clusterName).ID)
                                        .add(0x03)
                                        .add(targetDeviceNetworkAddress)
                                        .add(targetEndpointId)
                                        .build();
    MTResponse response = adapter->requestZDO("bindReq", bindPayload);
    if(response.isValid() && response.getDataInt8("status") == zstack::zdo::Status::SUCCESS){
        addBindData(clusterName, targetDeviceNetworkAddress, targetEndpointId);
        LOG("Bind success. clusterName: %s, targetDeviceNetworkAddress: %d, targetEndpointId: %d", clusterName.c_str(), targetDeviceNetworkAddress, targetEndpointId);
    }else{
        WARN("Bind failed. clusterName: %s, targetDeviceNetworkAddress: %d, targetEndpointId: %d", clusterName.c_str(), targetDeviceNetworkAddress, targetEndpointId);
    }
}

void EndPoint::unbindEndPoint(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId){
    std::vector<uint8_t> unbindPayload = DataBuilder()
                                        .add(deviceNetworkAddress)
                                        .add(deviceIeeeAddress)
                                        .add(endpointID)
                                        .add(zcl::cluster::CLUSTERS.at(clusterName).ID)
                                        .add(0x03)
                                        .add(targetDeviceNetworkAddress)
                                        .add(targetEndpointId)
                                        .build();
    MTResponse response = adapter->requestZDO("unbindReq", unbindPayload);
    if(response.isValid() && response.getDataInt8("status") == zstack::zdo::Status::SUCCESS){
        removeBindData(clusterName, targetDeviceNetworkAddress, targetEndpointId);
        LOG("Unbind success. clusterName: %s, targetDeviceNetworkAddress: %d, targetEndpointId: %d", clusterName.c_str(), targetDeviceNetworkAddress, targetEndpointId);
    }else{
        WARN("Unbind failed. clusterName: %s, targetDeviceNetworkAddress: %d, targetEndpointId: %d", clusterName.c_str(), targetDeviceNetworkAddress, targetEndpointId);
    }
}

void EndPoint::addBindData(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId){
    ep::BindData bindData;
    bindData.clusterId = zcl::cluster::CLUSTERS.at(clusterName).ID;
    bindData.targetDeviceNetworkAddress = targetDeviceNetworkAddress;
    bindData.targetEndpointId = targetEndpointId;
    auto it = std::find(binds.begin(), binds.end(), bindData);
    if(it == binds.end()){
        binds.push_back(bindData);
        // TODO [backup]
    }
}

void EndPoint::removeBindData(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId){
    ep::BindData bindData;
    bindData.clusterId = zcl::cluster::CLUSTERS.at(clusterName).ID;
    bindData.targetDeviceNetworkAddress = targetDeviceNetworkAddress;
    bindData.targetEndpointId = targetEndpointId;
    auto it = std::find(binds.begin(), binds.end(), bindData);
    if(it != binds.end()){
        binds.erase(it);
    }
}