#ifndef ZNP_H
#define ZNP_H

#include "zigbeespec/zstack.h"
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>
#include "adapter/MTResponse.h"
#include "adapter/SerialPort.h"
#include "util/utils.h"

class ZigbeeNetworkProcessor {
public:
    explicit ZigbeeNetworkProcessor(SerialPort* port);
    ~ZigbeeNetworkProcessor();

    ZigbeeNetworkProcessor(const ZigbeeNetworkProcessor&) = delete;
    ZigbeeNetworkProcessor& operator=(const ZigbeeNetworkProcessor&) = delete;

    bool init();

    /**
     * @brief Z-Stack 프로토콜에 맞는 요청 데이터를 생성
     * @param subsystem 대상 서브시스템
     * @param command 명령어 이름
     * @param data 명령어 데이터
     * @return 생성된 요청 데이터
     */
    void request(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data);
    MTResponse requestRetryWithReply(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data, int timeout = 6, int retry = 3);
    MTResponse requestWithReply(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data, int timeout = 6);

    /**
     * @brief Z-Stack 프로토콜에 맞는 요청 데이터를 생성
     * @param subsystem 대상 서브시스템
     * @param command 명령어 이름
     * @param data 명령어 데이터
     * @return 생성된 요청 데이터
     */
    std::vector<uint8_t> createRequest(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data);

    /**
     * @brief MT Command 목록에서 해당하는 명령어 찾기
     * @param subsystem 대상 서브시스템
     * @param command 명령어 이름
     * @return 찾은 MT Command
     * @throw std::runtime_error 명령어를 찾지 못한 경우
     */
    zstack::mtCmd findCommand(zstack::Subsystem subsystem, std::string command);

    std::future<std::vector<uint8_t>> beginSyncRead(zstack::Subsystem subsystem, std::string command, int timeout);


private:
    SerialPort* serialPort;

    bool isResetCommand(zstack::Subsystem subsystem, std::string command);
};


#endif // ZNP_H