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

class ZigbeeAdapter {
public:
    // 복사 생성자와 대입 연산자를 삭제
    ZigbeeAdapter(const ZigbeeAdapter&) = delete;
    ZigbeeAdapter& operator=(const ZigbeeAdapter&) = delete;
    // instance를 가져오는 정적 메서드 추가
    static ZigbeeAdapter* getInstance() {
        if (instance == nullptr) {
            instance = new ZigbeeAdapter();
        }
        return instance;
    }

    ~ZigbeeAdapter();
    bool start();
    MTResponse request(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data, int timeout = 6);
private:
    ZigbeeAdapter();
    static ZigbeeAdapter* instance;
    SerialPort* serialPort;

    std::vector<uint8_t> createRequest(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data);
    zstack::mtCmd findCommand(zstack::Subsystem subsystem, std::string command);
};

#endif // ZIGBEE_ADAPTER_H