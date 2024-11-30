#include "adapter/ZigbeeNetworkProcessor.h"

ZigbeeNetworkProcessor::ZigbeeNetworkProcessor(SerialPort* port) : serialPort(port) {}
ZigbeeNetworkProcessor::~ZigbeeNetworkProcessor() {}

bool ZigbeeNetworkProcessor::init() {
    
    if(serialPort->open() == false) {
        LOG("Failed to open serial port");
        return false;
    }

    return true;
}

// 요청 데이터를 z-stack 포멧에 맞게 생성하는 함수
std::vector<uint8_t> ZigbeeNetworkProcessor::createRequest(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data) {
    zstack::mtCmd it = findCommand(subsystem, command);

    uint8_t cmd1 = it.id;
    uint8_t cmd0 = static_cast<uint8_t>(it.type | subsystem);
    std::vector<uint8_t> rtn = {zstack::SOF, static_cast<uint8_t>(data.size()), cmd0, cmd1};

    // data 를 Little Endian 으로 변환
    uint32_t offset = 0;
    for(auto it_req = it.request.begin(); it_req != it.request.end(); ++it_req) {
        const auto& mtData = *it_req;
        bool isLastData = (it_req == std::prev(it.request.end()));
        if(isLastData && mtData.type == zstack::ParameterType::BUFFER) {
            // 마지막 데이터가 BUFFER 타입인 경우 남은 data를 LE 변환 없이 추가.
            std::vector<uint8_t> sliceData = std::vector<uint8_t>(data.begin() + offset, data.end());
            rtn.insert(rtn.end(), sliceData.begin(), sliceData.end());
        }else{
            std::vector<uint8_t> sliceData = std::vector<uint8_t>(data.begin() + offset, data.begin() + offset + mtData.size());
            std::vector<uint8_t> dataLE = Utils::convertToLittleEndian(sliceData, mtData.type);
            rtn.insert(rtn.end(), dataLE.begin(), dataLE.end());
            offset += mtData.size();
        }
    }

    // XOR all values except the first one
    uint8_t fcs = 0;
    for (size_t i = 1; i < rtn.size(); ++i) {
        fcs ^= rtn[i];
    }

    // Append the XOR result to the command
    rtn.push_back(fcs);

    return rtn;
}

// MT_CMD에서 command 찾기
zstack::mtCmd ZigbeeNetworkProcessor::findCommand(zstack::Subsystem subsystem, std::string command) {
    const auto& cmdList = zstack::MT_CMD.at(subsystem);
    auto it = std::find_if(cmdList.begin(), cmdList.end(), [&](const zstack::mtCmd& cmd) {
        return cmd.name == command;
    });

    if( it == cmdList.end()) {
        throw std::runtime_error("Command not found");
    }

    return *it;
}

// 받을 Response를 등록하고 future 반환
std::future<std::vector<uint8_t>> ZigbeeNetworkProcessor::beginSyncRead(zstack::Subsystem subsystem, std::string command, int timeout) {
    zstack::mtCmd it = findCommand(subsystem, command);
    return serialPort->startSyncRead(subsystem, it.id, timeout);
}

// 비동기로 요청
void ZigbeeNetworkProcessor::request(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> requestData = createRequest(subsystem,command,data);
    serialPort->write(requestData);
}

// 동기로 요청
MTResponse ZigbeeNetworkProcessor::requestWithReply(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data, int timeout) {
    zstack::mtCmd it = findCommand(subsystem, command);
    
    std::vector<uint8_t> getResponse;
    // TODO : request를 비동기로 다른 쓰레드 구성해서 하는 방법으로 구현해야 하나? 검토 필요!
    if(it.type == zstack::Type::SREQ){
        // SREQ는 항상 response가 있으므로 동기로 처리.
        int to = (command == "bdbStartCommissioning" || command == "startupFromApp") ? 40 : timeout;
        std::future<std::vector<uint8_t>> futureRes = beginSyncRead(subsystem, command, to);
        request(subsystem, command, data);
        try {
            getResponse = futureRes.get();
        } catch (const std::exception& e) {
            LOG("Error getting response: %s", e.what());
            throw e;
        }
    }else if(it.type == zstack::Type::AREQ){
        if(isResetCommand(subsystem, command)){
            // Reset command는 "resetInd" 응답을 받도록 동기로 처리.
            std::future<std::vector<uint8_t>> futureRes = beginSyncRead(zstack::Subsystem::SYS, "resetInd", 30);
            request(subsystem, command, data);
            try {
                getResponse = futureRes.get();
            } catch (const std::exception& e) {
                LOG("Error getting response: %s", e.what());
                throw e;
            }
        }else{
            // AREQ는 응답이 없으므로 비동기로 처리.
            request(subsystem, command, data);
        }
    }else{
        throw std::runtime_error("Invalid command type");
    }
    MTResponse rtnResponse(getResponse);
    return rtnResponse;
}

// 3회 재시도 요청
MTResponse ZigbeeNetworkProcessor::requestRetryWithReply(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data, int timeout, int retry) {
    if(retry <= 0) {
        throw std::runtime_error("Retry count must be greater than 0");
    }
    int i = 0;
    while(retry > i) {
        MTResponse response = requestWithReply(subsystem, command, data, timeout);
        if(response.isValid()) {
            return response;
        }
        i++;
    }
    throw std::runtime_error("Failed to get response");
}

bool ZigbeeNetworkProcessor::isResetCommand(zstack::Subsystem subsystem, std::string command) {
    return (subsystem == zstack::Subsystem::SYS && command == "resetReq") || (subsystem == zstack::Subsystem::SAPI && command == "systemReset");
}