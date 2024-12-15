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
    uint16_t ID;
    std::map<std::string, std::map<std::string, std::string>> clusters;
    uint64_t deviceIeeeAddress;
    uint16_t deviceNetworkAddress;
    std::vector<ep::BindInternal> binds;
    std::vector<ep::ConfiguredReportingInternal> configuredReportings;
    std::map<std::string, std::string> meta;
    std::queue<int> pendingRequests;

    void updateSimpleDescriptor();
    bool isSupportInputCluster(std::string clusterName);

    void readAttributes(std::string clusterName, std::vector<std::string> attributeNames);



private:
    static uint8_t transactionSequenceNumber;
    static std::mutex transactionSequenceMutex;
    static uint8_t getNextTransactionSequenceNumber() {
        std::lock_guard<std::mutex> lock(transactionSequenceMutex);
        return transactionSequenceNumber++;
    }

    ZigbeeAdapter* adapter;

    // ZCL 프레임 생성 메소드 : Header + Payload
    std::vector<uint8_t> createZclCommand(std::string commandName, std::vector<uint8_t> data);
    std::vector<uint8_t> createZclHeader(std::string commandName, 
                                                zcl::frame::Type frameType = zcl::frame::Type::GLOBAL,
                                                bool manufacturerSpecific = false,
                                                zcl::frame::Direction direction = zcl::frame::Direction::CLIENT_TO_SERVER, 
                                                bool disableDefaultResponse = true);
    
    std::vector<uint8_t> createZclPayload(std::string commandName, std::vector<uint8_t> data);

    uint8_t getZclDataTypeLength(zcl::DataType dataType);
};
#endif // ENDPOINT_H
