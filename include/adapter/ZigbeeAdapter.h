#ifndef ZIGBEE_ADAPTER_H
#define ZIGBEE_ADAPTER_H
#include <iostream>
#include <string>
#include <algorithm>
#include <vector>
#include <future>
#include <map>
#include <set>
#include "adapter/SerialPort.h"
#include "zigbeespec/zstack.h"
#include "util/log.h"
#include "adapter/MTResponse.h"
#include "adapter/ZigbeeNetworkProcessor.h"
#include "adapter/ZigbeeAdapterNV.h"
#include "util/DataBuilder.h"
#include "controller/device/ZCLFrame.h"

class ZigbeeAdapter {
public:
    ZigbeeAdapter();
    ~ZigbeeAdapter();
    
    ZigbeeAdapter(const ZigbeeAdapter&) = delete;
    ZigbeeAdapter& operator=(const ZigbeeAdapter&) = delete;
    bool start();

    using CallbackType = std::function<void(const MTResponse&)>;
    void setCallback(std::string command, CallbackType callback);

    /**
     * @brief SerialPort로부터 수신된 데이터를 처리하는 함수
     * @details SerialPort의 callback으로 등록되어 데이터 수신 시 호출됨
     * @param data 수신된 데이터 바이트 배열(Raw data. 원본 데이터)
     */
    void receivedDataHandler(const MTResponse& response);

    uint64_t getCoordinatorIEEE();

    // SerialPort에 데이터 수신 시 호출되는 callback 등록 함수
    void registerDataHandler();

    MTResponse requestZDO(std::string command, const std::vector<uint8_t>& data);
    MTResponse sendZclFrameToEndpoint(uint16_t deviceNwkAddr, uint8_t destEndpoint, uint8_t srcEndpoint, uint16_t clusterId, const ZCLFrame& zclFrameData, uint8_t retryCount = 0);
    
    // FOR TEST
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request);
private:
    static uint8_t transId;
    static std::mutex transIdMutex;
    static uint8_t getNextTransId() {
        std::lock_guard<std::mutex> lock(transIdMutex);
        return transId++;
    }

    SerialPort* serialPort;
    ZigbeeNetworkProcessor* znp;
    ZigbeeAdapterNV* nvAdapter;

    void beginStartup();
    void StartCommissioning();
    void ClearAdapter();
    void ResetAdapter();
    void registerEndpoints();
    void addToGroup(const uint8_t& endpoint, const uint16_t& groupId);

    std::map<std::string, CallbackType> callbackMap;

    bool isZdoResponse(const std::string& command);

};

#endif // ZIGBEE_ADAPTER_H