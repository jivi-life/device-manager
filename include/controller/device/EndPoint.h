#ifndef ENDPOINT_H
#define ENDPOINT_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <queue>
#include <mutex>
#include "adapter/ZigbeeAdapter.h"
#include "zigbeespec/zstack.h"
#include "zigbeespec/zcl.h"
#include "util/utils.h"
#include "util/log.h"
#include "controller/device/ZCLFrame.h"
#include "controller/device/ZCLFrameResponse.h"
#include "util/json.h"

namespace ep{
    struct BindInternal{
        uint16_t cluster;
        std::string type;
        std::string deviceIeeeAddress;
        uint16_t endpointID;
        uint16_t groupID;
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
    EndPoint(ZigbeeAdapter* adapter, uint8_t id, uint16_t deviceNetworkAddress, uint64_t deviceIeeeAddress);
    ~EndPoint() = default;

    uint8_t deviceID;
    std::vector<uint16_t> inputClusters;
    std::vector<uint16_t> outputClusters;
    uint16_t profileID;
    uint8_t endpointID;
    json clusters;
    uint64_t deviceIeeeAddress;
    uint16_t deviceNetworkAddress;
    std::vector<ep::BindInternal> binds;
    std::vector<ep::ConfiguredReportingInternal> configuredReportings;
    json meta;
    std::queue<int> pendingRequests;

    void updateSimpleDescriptor();
    bool isSupportInputCluster(std::string clusterName);

    ZCLFrameResponse readAttributeByName(std::string clusterName, std::string attributeName);
    ZCLFrameResponse readAttributeById(std::string clusterName, uint16_t attributeId);

    void readGenBasic();

private:
    ZigbeeAdapter* adapter;

    // ZCL data request.
    MTResponse requestZcl(uint16_t clusterID, const ZCLFrame& zclCommand);

};
#endif // ENDPOINT_H
