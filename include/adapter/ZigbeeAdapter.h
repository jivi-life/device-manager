#ifndef ZIGBEE_ADAPTER_H
#define ZIGBEE_ADAPTER_H
#include "adapter/SerialPort.h"
#include <iostream>
#include <string>
#include <algorithm>
#include <vector>
#include "zigbeespec/zstack.h"
#include "util/log.h"
#include <future>
#include "adapter/MTResponse.h"
#include "adapter/ZigbeeNetworkProcessor.h"
#include "adapter/ZigbeeNVAdapter.h"

class ZigbeeAdapter {
public:
    ZigbeeAdapter();
    ~ZigbeeAdapter();
    
    ZigbeeAdapter(const ZigbeeAdapter&) = delete;
    ZigbeeAdapter& operator=(const ZigbeeAdapter&) = delete;
    bool start();

    // FOR TEST
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request);
private:
    static ZigbeeAdapter* instance;
    SerialPort* serialPort;
    ZigbeeNetworkProcessor* znp;
    ZigbeeNVAdapter* nvAdapter;

    void beginStartup();
    void StartCommissioning();
    void ClearAdapter();
    void ResetAdapter();
};

#endif // ZIGBEE_ADAPTER_H