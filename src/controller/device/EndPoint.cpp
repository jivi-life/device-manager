#include "controller/device/EndPoint.h"

EndPoint::EndPoint(ZigbeeAdapter* adapter, uint8_t id, uint16_t deviceNetworkAddress, uint64_t deviceIeeeAddress)
    : adapter(adapter), endpointID(id), deviceNetworkAddress(deviceNetworkAddress), deviceIeeeAddress(deviceIeeeAddress) {
    deviceID = 0;
    inputClusters = std::vector<uint16_t>();
    outputClusters = std::vector<uint16_t>();
    clusters = json::object();
    binds = std::vector<ep::BindInternal>();
    configuredReportings = std::vector<ep::ConfiguredReportingInternal>();
    meta = json::object();
    pendingRequests = std::queue<int>();
}

void EndPoint::updateSimpleDescriptor() {
    //"simpleDescReq" 요청은 "simpleDescRsp" 응답을 받는다.
    MTResponse response = adapter->requestZDO("simpleDescReq", DataBuilder().add(deviceNetworkAddress).add(deviceNetworkAddress).add(endpointID).build());
    if(response.isValid() && response.getDataUint8("status") == 0) {
        this->profileID = response.getDataUint16("profileid");
        this->deviceID = response.getDataUint16("deviceid");
        this->inputClusters = response.getDataListUint16("inclusterlist");
        this->outputClusters = response.getDataListUint16("outclusterlist");
        LOG("profileID: %d, deviceID: %d, inputClusters: %s, outputClusters: %s", profileID, deviceID, utils::hex16String(inputClusters).c_str(), utils::hex16String(outputClusters).c_str());
    }else{
        throw std::runtime_error("EndPoint::updateSimpleDescriptor - Failed to request simple descriptor");
    }
}

bool EndPoint::isSupportInputCluster(std::string clusterName) {
    return std::find(inputClusters.begin(), inputClusters.end(), zcl::cluster::CLUSTERS.at(clusterName).ID) != inputClusters.end();
}

// Cluster attribute read 는 여러개의 attribute를 하나의 요청으로 읽어올 수도 있으나 수신데이터의 처리가 어렵기에 하나씩 읽는 방식을 사용한다.
ZCLFrameResponse EndPoint::readAttributeById(std::string clusterName, uint16_t attributeId) {
    const zcl::cluster::clusterDefinition& targetCluster = zcl::cluster::CLUSTERS.at(clusterName);
    try{
        ZCLFrame readZclFrame("read", DataBuilder().add(attributeId).build());
        // zcl "read" 요청은 "readRsp" 응답을 받는다.
        MTResponse readResponse = requestZcl(targetCluster.ID, readZclFrame);
        ZCLFrameResponse readZclFrameResponse(readResponse.getDataBuffer("data"));
        return readZclFrameResponse;
    }catch(const std::exception& e){
        LOG("ERROR - Failed to read attribute %d. %s", attributeId, e.what());
        throw;
    }
}
ZCLFrameResponse EndPoint::readAttributeByName(std::string clusterName, std::string attributeName) {
    return readAttributeById(clusterName, zcl::cluster::CLUSTERS.at(clusterName).attributes.at(attributeName).ID);
}

// requestZcl은 EndPoint cluster에 zclCommand를 보내는 메소드.
// ZCL 프레임 요청 = AF-dataRequest 요청
MTResponse EndPoint::requestZcl(uint16_t clusterID, const ZCLFrame& zclCommand) {
    // return은 AF(callback)-incomingMsg 응답을 받음.
    return adapter->sendZclFrameToEndpoint(deviceNetworkAddress, endpointID, 0, clusterID, zclCommand);
}

void EndPoint::readGenBasic() {
    const zcl::cluster::clusterDefinition& targetCluster = zcl::cluster::CLUSTERS.at("genBasic");
    const std::vector<std::string> attributeNames = {"modelId", "manufacturerName", "appVersion", "zclVersion", "powerSource", "stackVersion", "dateCode", "swBuildId", "hwVersion"};
    
    for(const std::string& attributeName : attributeNames) {
        uint16_t targetAttrId = targetCluster.attributes.at(attributeName).ID;
        try{
            ZCLFrameResponse res = readAttributeById("genBasic", targetAttrId);
            if(attributeName == "modelId" || attributeName == "manufacturerName" || attributeName == "swBuildId" || attributeName == "dateCode") {
                clusters[attributeName] = res.getAttrDataString(targetAttrId);
            }else{
                clusters[attributeName] = res.getAttrDataUint8(targetAttrId);
            }
        }catch(const std::exception& e){
            LOG("ERROR - Failed to read attribute %s. %s", attributeName.c_str(), e.what());
        }
    }
}