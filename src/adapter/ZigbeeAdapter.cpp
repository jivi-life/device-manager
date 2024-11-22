#include "adapter/ZigbeeAdapter.h"
ZigbeeAdapter* ZigbeeAdapter::instance = nullptr;

ZigbeeAdapter::ZigbeeAdapter() {
    // Constructor implementation
    serialPort = new SerialPort("/dev/ttyACM0", 115200);
}

ZigbeeAdapter::~ZigbeeAdapter() {
    // Destructor implementation
    LOG("Destroying Zigbee Adapter");
    // Clean up resources if necessary
    serialPort->close();
    delete serialPort;
    delete instance;
    instance = nullptr;
}

bool ZigbeeAdapter::start() {
    LOG("Starting Zigbee Adapter");
    if(serialPort->open() == false) {
        LOG("Failed to open serial port");
        return false;
    }

    // Send ping
    for(int i = 0; i < 3; i++) {
        MTResponse responsePing = request(zstack::Subsystem::SYS, "ping", {});
        if(responsePing.isValid()) {
            break;
        }
        LOG("Ping response empty, retrying... (%d/3)", i+1);
        if(i+1 == 3) {
            LOG("Failed to get ping response");
            return false;
        }
    }
    
    // version
    LOG("Request version");
    MTResponse responseVer = request(zstack::Subsystem::SYS,"version",{});
    if(responseVer.isValid()) {
        LOG("transportrev: %d", responseVer.getDataInt8("transportrev"));
        LOG("product: %d", responseVer.getDataInt8("product"));
        LOG("majorrel: %d", responseVer.getDataInt8("majorrel"));
        LOG("minorrel: %d", responseVer.getDataInt8("minorrel"));
        LOG("maintrel: %d", responseVer.getDataInt8("maintrel"));
        LOG("revision: %d", responseVer.getDataInt32("revision"));
    }

    return true;
}

MTResponse ZigbeeAdapter::request(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data, int timeout) {
    std::vector<uint8_t> requestData = createRequest(subsystem,command,data);
    zstack::mtCmd it = findCommand(subsystem, command);
    
    std::vector<uint8_t> getResponse;
    LOG("Request command: %s", command.c_str());
    if(it.response.empty()){
        LOG("NO RESPONSE");
        // MT_CMD에 정의된 response 없으면 데이터 전송하고 끝.
        serialPort->write(requestData);
    }else{
        LOG("RESPONSE EXISTS, startAsyncRead %d, %d", subsystem, it.id);
        // MT_CMD에 정의된 response 있으면 비동기로 startAsyncRead 호출하여 응답 받고 return.
        std::future<std::vector<uint8_t>> futureRes = serialPort->startAsyncRead(subsystem, it.id, timeout);
        serialPort->write(requestData);
        try {
            getResponse = futureRes.get();
        } catch (const std::exception& e) {
            LOG("Error getting response: %s", e.what());
        }
    }
    MTResponse rtnResponse(getResponse);
    return rtnResponse;
}

// 요청 데이터를 z-stack 포멧에 맞게 생성하는 함수
std::vector<uint8_t> ZigbeeAdapter::createRequest(zstack::Subsystem subsystem, std::string command, const std::vector<uint8_t>& data) {
    zstack::mtCmd it = findCommand(subsystem, command);

    uint8_t cmd1 = it.id;
    uint8_t cmd0 = static_cast<uint8_t>(it.type | subsystem);
    std::vector<uint8_t> rtn = {zstack::SOF, static_cast<uint8_t>(data.size()), cmd0, cmd1};
    rtn.insert(rtn.end(), data.begin(), data.end());

    // XOR all values except the first one
    uint8_t fcs = 0;
    for (size_t i = 1; i < rtn.size(); ++i) {
        fcs ^= rtn[i];
    }

    // Append the XOR result to the command
    rtn.push_back(fcs);

    // FOR TEST : Log the command in hexadecimal format
    std::stringstream ss;
    for (const auto& byte : rtn) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    std::string commandStr = ss.str();
    LOG("Command: %s", commandStr.c_str());
    // Return the command for verification or further processing
    return rtn;
}

// MT_CMD에서 command 찾기
zstack::mtCmd ZigbeeAdapter::findCommand(zstack::Subsystem subsystem, std::string command) {
    const auto& cmdList = zstack::MT_CMD[subsystem];
    auto it = std::find_if(cmdList.begin(), cmdList.end(), [&](const zstack::mtCmd& cmd) {
        return cmd.name == command;
    });

    if( it == cmdList.end()) {
        throw std::runtime_error("Command not found");
    }

    return *it;
}
