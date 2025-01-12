#ifndef ENDPOINT_H
#define ENDPOINT_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <queue>
#include <optional>
#include "adapter/ZigbeeAdapter.h"
#include "zigbeespec/zstack.h"
#include "zigbeespec/zcl.h"
#include "util/utils.h"
#include "util/log.h"
#include "controller/device/ZCLFrame.h"
#include "controller/device/ZCLFrameResponse.h"
#include "util/json.h"

namespace ep{
    struct BindData{
        uint16_t clusterId;
        uint16_t targetDeviceNetworkAddress;
        uint8_t targetEndpointId;
        bool operator==(const BindData& other) const {
            return clusterId == other.clusterId &&
                   targetDeviceNetworkAddress == other.targetDeviceNetworkAddress &&
                   targetEndpointId == other.targetEndpointId;
        }
    };
    
    struct ConfiguredReportingInternal {
        uint16_t cluster;
        uint16_t attrId;
        uint16_t minRepIntval;
        uint16_t maxRepIntval;
        uint16_t repChange;
        uint16_t manufacturerCode;
    };
}

class EndPoint {
public:
    EndPoint(ZigbeeAdapter* adapter, uint8_t id, uint16_t deviceNetworkAddress, uint64_t deviceIeeeAddress, std::optional<uint16_t> manufacturerID);
    ~EndPoint() = default;

    uint8_t getEndpointID() const;

    void updateSimpleDescriptor();
    bool isSupportInputCluster(std::string clusterName);

    // Global cluster command.
    void readGenBasic();
    void readResponse(std::string clusterName, ZCLFrameResponse readReqZclFrame);
    void defaultResponse(std::string clusterName, std::string commandName, zcl::Status status, zcl::frame::Direction direction, uint8_t frameTransactionNumber);

    void readAllAttributes();
    
    ZCLFrameResponse readAttribute(std::string clusterName, std::string attributeName);
    ZCLFrameResponse readAttribute(std::string clusterName, uint16_t attributeId);

    // Specific cluster command.
    MTResponse requestCommand(std::string clusterName, std::string commandName, std::vector<uint8_t> payload, zcl::frame::Direction direction = zcl::frame::Direction::CLIENT_TO_SERVER, bool disableDefaultResponse = true);

    // clusters 변수 업데이트 용
    void updateClusterAttribute(uint16_t clusterId, uint16_t attributeId, std::vector<uint8_t> attributeData);
    void updateClusterAttribute(uint16_t clusterId, std::string attributeName, std::vector<uint8_t> attributeData);
    void updateClusterAttribute(std::string clusterName, uint16_t attributeId, std::vector<uint8_t> attributeData);
    void updateClusterAttribute(std::string clusterName, std::string attributeName, std::vector<uint8_t> attributeData);
    
    bool hasCluster(std::string clusterName) const;
    bool hasAttribute(std::string clusterName, std::string attributeName) const;
    
    // clusters 변수를 json으로 변환하는 메소드.
    json getClusterDataToJson() const;
    // json을 clusters 변수로 변환하는 메소드.
    void setJsonToClusterData(json clusterJson);

    std::vector<uint8_t> getAttributeRawData(std::string clusterName, std::string attributeName) const;
    uint8_t getAttrDataUint8(std::string clusterName, std::string attributeName) const;
    uint16_t getAttrDataUint16(std::string clusterName, std::string attributeName) const;
    uint32_t getAttrDataUint32(std::string clusterName, std::string attributeName) const;
    uint64_t getAttrDataUint64(std::string clusterName, std::string attributeName) const;
    std::string getAttrDataString(std::string clusterName, std::string attributeName) const;

    uint8_t getDeviceDescriptionID() const;
    
    std::map<std::string, std::map<std::string, zcl::cluster::SavedAttribute>> getClusters() const;

    void bindEndPoint(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId);
    void unbindEndPoint(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId);

private:
    ZigbeeAdapter* adapter;
    
    // Device Description Id. 참고enum-zstack::endpoint::DeviceDescriptionId.
    uint8_t deviceDescriptionID;
    uint16_t deviceNetworkAddress;
    uint64_t deviceIeeeAddress;
    std::optional<uint16_t> manufacturerID;

    std::vector<uint16_t> inputClusters;
    std::vector<uint16_t> outputClusters;
    uint16_t profileID;
    uint8_t endpointID;
    // EndPoint의 모든 cluster 데이터를 저장하는 변수.
    // 형식 : {clusterName: {attributeName: {attrId, data}}}
    std::map<std::string, std::map<std::string, zcl::cluster::SavedAttribute>> clusters;
    std::vector<ep::BindData> binds;
    std::vector<ep::ConfiguredReportingInternal> configuredReportings;
    json meta;
    std::queue<int> pendingRequests;

    // 바인딩 데이터 저장 변수.

    // ZCL data request.
    MTResponse requestZcl(std::string clusterName
                        , std::string commandName
                        , zcl::frame::Type frameType
                        , zcl::frame::Direction direction
                        , std::vector<uint8_t> zclFramePayload
                        , zcl::requestZclOption option = zcl::requestZclOption());

    std::string getClusterName(uint16_t clusterId);
    std::string getAttributeName(uint16_t clusterId, uint16_t attributeId);
    std::string getAttributeName(std::string clusterName, uint16_t attributeId);
    
    json getAttributeDataJson(std::string clusterName, std::string attributeName) const;
    std::vector<uint8_t> getJsonToAttributeData(std::string clusterName, std::string attributeName, json attributeJsonData) const;

    void addBindData(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId);
    void removeBindData(std::string clusterName, uint16_t targetDeviceNetworkAddress, uint8_t targetEndpointId);
};
#endif // ENDPOINT_H
