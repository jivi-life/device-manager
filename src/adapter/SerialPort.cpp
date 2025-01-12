#include "adapter/SerialPort.h"

SerialPort::SerialPort(const std::string& portName) 
    : portName(portName), fileDescriptor(-1) 
{
    LOG("SerialPort Created. Port: %s", portName.c_str());
}

SerialPort::~SerialPort() {
    if (fileDescriptor != -1) {
        tcflush(fileDescriptor, TCIOFLUSH); // 남은 데이터 플러시
        stopBackgroundThread();  // 백그라운드 스레드 중지
        stopCallbackProcessThread(); // Adapter callback 스레드 중지
        
        struct termios tio;
        memset(&tio, 0, sizeof(tio));
        tcsetattr(fileDescriptor, TCSANOW, &tio); // 시리얼 포트 설정 초기화
        ::close(fileDescriptor); // 시리얼 포트 닫기
        fileDescriptor = -1;
    }
    LOG("SerialPort Destroyed");
}

bool SerialPort::open() {
    // LOG("Trying to open serial port: %s", portName.c_str());
    fileDescriptor = ::open(portName.c_str(), O_RDWR | O_NOCTTY | O_SYNC);
    if (fileDescriptor == -1) {
        ERROR("Error opening serial port: %s", strerror(errno));
        return false;
    }

    struct termios tty;
    memset(&tty, 0, sizeof tty);
    if (tcgetattr(fileDescriptor, &tty) != 0) {
        ERROR("Error from tcgetattr: %s", strerror(errno));
        return false;
    }
    
    tcflush(fileDescriptor, TCIOFLUSH); // 시작 전 남아있는 데이터 플러시.

    cfsetospeed(&tty, B115200);
    cfsetispeed(&tty, B115200);

    tty.c_iflag &= ~IGNBRK;
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN]  = 0;

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;     // 8 Data Bits
    tty.c_cflag |= (CLOCAL | CREAD);                // Enable receiver
    tty.c_cflag &= ~(PARENB | PARODD);              // No Parity
    tty.c_cflag &= ~CSTOPB;                         // 1 Stop Bit
    tty.c_cflag &= ~CRTSCTS;                        // Enable Flow Control (RTS/CTS)

    if (tcsetattr(fileDescriptor, TCSANOW, &tty) != 0) {
        ERROR("Error from tcsetattr: %s", strerror(errno));
        return false;
    }

    LOG("Serial port opened. Trying to start thread");
    startBackgroundThread();
    startCallbackProcessThread();

    return true;
}

std::vector<uint8_t> SerialPort::read() {
    uint8_t byte;
    std::vector<uint8_t> frame;
    
    // 시작 구분자(FE) 찾기
    while (::read(fileDescriptor, &byte, 1) > 0) {
        if (byte == 0xFE) {
            frame.push_back(byte);
            break;
        }
    }

    if (frame.empty()) {
        return frame;  // 시작 구분자를 찾지 못함
    }

    // length 읽기
    if (::read(fileDescriptor, &byte, 1) <= 0) {
        return std::vector<uint8_t>();
    }
    uint8_t length = byte;
    frame.push_back(byte);

    // 나머지 프레임 읽기 (cmd0, cmd1, payload, checksum)
    size_t remainingBytes = length + 3;  // cmd0 + cmd1 + payload + checksum
    for (size_t i = 0; i < remainingBytes; i++) {
        if (::read(fileDescriptor, &byte, 1) <= 0) {
            return std::vector<uint8_t>();
        }
        frame.push_back(byte);
    }

    return frame;
}

int SerialPort::write(const std::vector<uint8_t> buffer) {
    // FOR TEST : 모든 송신 메세지 출력.
    printData("S", MTResponse(buffer));

    int bytesWritten = ::write(fileDescriptor, buffer.data(), buffer.size());
    if (bytesWritten < 0) {
        ERROR("Error writing to serial port: %s", strerror(errno));
    }

    return bytesWritten;
}

void SerialPort::backgroundRead() {
    LOG("Start backgroundRead");
    fd_set readfds;
    struct timeval timeout;

    while (keepReading) {
        FD_ZERO(&readfds);
        FD_SET(fileDescriptor, &readfds);
        
        // 100ms 타임아웃 설정
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000;

        int result = select(fileDescriptor + 1, &readfds, nullptr, nullptr, &timeout);

        if (result > 0 && FD_ISSET(fileDescriptor, &readfds)) {
            std::vector<uint8_t> responseData = this->read();
            if (responseData.size() > 0) {
                MTResponse mtResponseData(responseData);
                // FOR TEST : 모든 수신 메세지 출력.
                printData("R", mtResponseData);
                
                // startSyncRead 에서 등록된 응답 처리.
                bool isResponseToSyncRead = respondToSyncRead(mtResponseData);
                // startSyncReadZcl 에서 등록된 응답 처리.
                isResponseToSyncRead = respondToZclSyncRead(mtResponseData) || isResponseToSyncRead;
                
                // Adapter callback 처리를 위해 queue에 추가.
                if(isResponseToSyncRead == false) {
                    // TODO [검토] : SyncRead 응답을 준 요청이어도 Callback을 호출해야 하는지 검토는 필요.
                    std::lock_guard<std::mutex> lock(callbackDataMutex);
                    callbackDataQueue.push(responseData);
                    callbackDataCondition.notify_one();
                }
            } else {
                ERROR("Error reading from serial port");
            }
        } else if (result < 0) {
            ERROR("Error in select(): %s", strerror(errno));
            break;
        }
    }
    LOG("End backgroundRead");
}

void SerialPort::startBackgroundThread() {
    if (!readThread.joinable()) {
        keepReading = true;
        // LOG("Start background thread");
        readThread = std::thread(&SerialPort::backgroundRead, this);
    }
}

void SerialPort::stopBackgroundThread() {
    keepReading = false;
    if (readThread.joinable()) {
        readThread.join();
    }
}

std::future<MTResponse> SerialPort::startSyncRead(uint8_t expectedType, uint8_t expectedId, int timeout) {
    std::promise<MTResponse> promise;
    std::future<MTResponse> future = promise.get_future();

    auto requestKey = std::make_pair(expectedType, expectedId);

    {
        std::lock_guard<std::mutex> lock(syncReadMutex);
        // 요청 추가
        syncReadQueue[requestKey] = std::move(promise);
    }

    // 타임아웃 처리
    std::thread([this, requestKey, timeout]() {
        std::this_thread::sleep_for(std::chrono::seconds(timeout));
        {
            std::lock_guard<std::mutex> lock(syncReadMutex);
            auto it = syncReadQueue.find(requestKey);
            if (it != syncReadQueue.end()) {
                // 타임아웃 발생 시 ErrorCode MTResponse 및 요청 삭제
                WARN("Timeout exceeded for request %d, %d", requestKey.first, requestKey.second);
                it->second.set_value(MTResponse(mtresponse::ErrorCode::TIMEOUT));
                syncReadQueue.erase(it);
            }
        }
    }).detach();

    return future;
}

bool SerialPort::respondToSyncRead(const MTResponse& responseData) {
    uint8_t subsystem = responseData.getSubsystem();
    uint8_t receivedId = responseData.getId();
    
    auto requestKey = std::make_pair(subsystem, receivedId);
    {
        std::lock_guard<std::mutex> lock(syncReadMutex);
        auto it = syncReadQueue.find(requestKey);
        if (it != syncReadQueue.end()) {
            // 특수 case "stateChangeInd" 0x09 일때만 처리. (코디네이터로 시작하는 상태 정보 값임)
            if(responseData.getCommand() == "stateChangeInd" && responseData.getDataInt8("state") != 0x09) return false;
            
            it->second.set_value(responseData);
            syncReadQueue.erase(it);
            return true;
        }
    }
    return false;
}

std::future<MTResponse> SerialPort::startSyncReadZcl(const zcl::ZclRequestResponseMap& zclReqResMap) {
    std::promise<MTResponse> promise;
    std::future<MTResponse> future = promise.get_future();

    {
        std::lock_guard<std::mutex> lock(zclSyncReadMutex);
        // 요청 추가
        zclSyncReadQueue[zclReqResMap] = std::move(promise);
    }

    // 타임아웃 처리
    std::thread([this, zclReqResMap]() {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        {
            std::lock_guard<std::mutex> lock(zclSyncReadMutex);
            for(auto it = zclSyncReadQueue.begin(); it != zclSyncReadQueue.end(); ++it) {
                if(it->first == zclReqResMap) {
                    WARN("Timeout exceeded for request %d", it->first.transactionSequenceNumber.value_or(0));
                    it->second.set_value(MTResponse(mtresponse::ErrorCode::TIMEOUT));
                    zclSyncReadQueue.erase(it);
                    break;
                }
            }
        }
    }).detach();

    return future;
}

bool SerialPort::respondToZclSyncRead(const MTResponse& responseData) {
    if(responseData.isValid() 
    && responseData.getSubsystem() == zstack::Subsystem::AF 
    && (responseData.getCommand() == "incomingMsg" || responseData.getCommand() == "incomingMsgExt")
    && zclSyncReadQueue.size() > 0)
    {
        /* incomingMsg
        {"groupid", ParameterType::UINT16},
        {"clusterid", ParameterType::UINT16},
        {"srcaddr", ParameterType::UINT16},
        {"srcendpoint", ParameterType::UINT8},
        {"dstendpoint", ParameterType::UINT8},
        {"wasbroadcast", ParameterType::UINT8},
        {"linkquality", ParameterType::UINT8},
        {"securityuse", ParameterType::UINT8},
        {"timestamp", ParameterType::UINT32},
        {"transseqnumber", ParameterType::UINT8},
        {"len", ParameterType::UINT8},
        {"data", ParameterType::BUFFER},
        */
        /* incomingMsgExt
        {"groupid", ParameterType::UINT16},
        {"clusterid", ParameterType::UINT16},
        * {"srcaddrmode", ParameterType::UINT8},
        * {"srcaddr", ParameterType::IEEEADDR},
        {"srcendpoint", ParameterType::UINT8},
        * {"srcpanid", ParameterType::UINT16},
        {"dstendpoint", ParameterType::UINT8},
        {"wasbroadcast", ParameterType::UINT8},
        {"linkquality", ParameterType::UINT8},
        {"securityuse", ParameterType::UINT8},
        {"timestamp", ParameterType::UINT32},
        {"transseqnumber", ParameterType::UINT8},
        * {"len", ParameterType::UINT16},
        {"data", ParameterType::BUFFER},
        */
        
        // uint16_t groupId = responseData.getDataUint16("groupid");
        uint16_t clusterId = responseData.getDataUint16("clusterid");
        // TODO : "incomingMsgExt"의 IEEEADDR 경우에 대한 처리 필요. 현재 "incomingMsgExt"로 들어오면 에러 발생하는 상황.
        uint16_t srcAddr = responseData.getDataUint16("srcaddr");
        uint8_t endpoint = responseData.getDataUint8("srcendpoint");
        // uint8_t dstEndpoint = responseData.getDataUint8("dstendpoint");
        // uint8_t linkQuality = responseData.getDataUint8("linkquality");
        // bool wasBroadcast = responseData.getDataUint8("wasbroadcast") == 1;
        // uint16_t len = responseData.getCommand() == "incomingMsg" ? responseData.getDataUint8("len") : responseData.getDataUint16("len");
        std::vector<uint8_t> zclFrameRawData = responseData.getDataBuffer("data");
        ZCLFrameResponse zclFrameData(zclFrameRawData, false);
        zcl::ZclRequestResponseMap zclResponseMap = {
            .address = srcAddr,
            .endpoint = endpoint,
            .clusterId = clusterId,
            .frameType = zclFrameData.getFrameType(),
            .direction = zclFrameData.getDirection(),
            .transactionSequenceNumber = zclFrameData.getZclFrameTransactionId(),
            .commandIdentifier = zclFrameData.getCommandIdentifier(),
        };
        {
            std::lock_guard<std::mutex> lock(zclSyncReadMutex);
            for(auto it = zclSyncReadQueue.begin(); it != zclSyncReadQueue.end(); ++it) {
                if(it->first == zclResponseMap) {
                    LOG("This request is in queue. transseqnumber: %d", it->first.transactionSequenceNumber.value_or(0));
                    it->second.set_value(responseData);
                    zclSyncReadQueue.erase(it);
                    return true;
                }
            }
        }
    }
    return false;
}

// FOR TEST
void SerialPort::printData(const std::string& RSType, const MTResponse& data) {
    // 전체 Raw data.
    std::string commandStr;
    for(auto byte : data.getData()) {
        commandStr += std::to_string(byte) + " ";
    }
    
    // type, subsystem 명 찾기.
    std::string typeName;
    switch(data.getType()) {
        case zstack::Type::POLL: typeName = "POLL"; break;
        case zstack::Type::SREQ: typeName = "SREQ"; break;
        case zstack::Type::AREQ: typeName = "AREQ"; break;
        case zstack::Type::SRSP: typeName = "SRSP"; break;
        default: typeName = "UNKNOWN"; break;
    }

    std::string subsystemName;
    switch(data.getSubsystem()) {
        case zstack::Subsystem::SYS: subsystemName = "SYS"; break;
        case zstack::Subsystem::MAC: subsystemName = "MAC"; break;
        case zstack::Subsystem::NWK: subsystemName = "NWK"; break;
        case zstack::Subsystem::AF: subsystemName = "AF"; break;
        case zstack::Subsystem::ZDO: subsystemName = "ZDO"; break;
        case zstack::Subsystem::SAPI: subsystemName = "SAPI"; break;
        case zstack::Subsystem::UTIL: subsystemName = "UTIL"; break;
        case zstack::Subsystem::DEBUG: subsystemName = "DEBUG"; break;
        case zstack::Subsystem::APP: subsystemName = "APP"; break;
        case zstack::Subsystem::APP_CNF: subsystemName = "APP_CNF"; break;
        case zstack::Subsystem::GREEN_POWER: subsystemName = "GREEN_POWER"; break;
        default: subsystemName = "UNKNOWN"; break;
    }

    // 실제 data 부분(payload) 로 찾기.
    std::stringstream payloadSS;
    for(uint8_t byte : data.getData()) {
        payloadSS << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << " ";
    }
    std::string payloadStr = payloadSS.str();
    LOG("%s:[%s] %s,%s(%d,%d) {%s} | Raw data: %s", RSType.c_str(), typeName.c_str(), subsystemName.c_str(), data.getCommand().c_str(),data.getSubsystem(), data.getId(), payloadStr.c_str(), commandStr.c_str());
} 

void SerialPort::setAdapterCallback(CallbackType callback) {
    adapterCallback = callback;
}

void SerialPort::processCallbackQueuedData() {
    while (keepCallbackProcessing) {
        std::vector<uint8_t> callbackData;
        {
            std::unique_lock<std::mutex> lock(callbackDataMutex);
            callbackDataCondition.wait(lock, [this] { 
                return !callbackDataQueue.empty() || !keepCallbackProcessing; 
            });
            
            if (!keepCallbackProcessing) break;
            
            callbackData = callbackDataQueue.front();
            callbackDataQueue.pop();
        }

        if (adapterCallback) {
            adapterCallback(MTResponse(callbackData));
        }
    }
}

void SerialPort::startCallbackProcessThread() {
    if (!callbackProcessThread.joinable()) {
        keepCallbackProcessing = true;
        callbackProcessThread = std::thread(&SerialPort::processCallbackQueuedData, this);
    }
}

void SerialPort::stopCallbackProcessThread() {
    keepCallbackProcessing = false;
    callbackDataCondition.notify_one();
    if (callbackProcessThread.joinable()) {
        callbackProcessThread.join();
    }
}

void SerialPort::cancelSyncRead(uint8_t expectedType, uint8_t expectedId) {
    {
        std::lock_guard<std::mutex> lock(syncReadMutex);
        auto it = syncReadQueue.find(std::make_pair(expectedType, expectedId));
        if (it != syncReadQueue.end()) {
            it->second.set_exception(std::make_exception_ptr(std::runtime_error("Canceled")));
            syncReadQueue.erase(it);
        }
    }
}

void SerialPort::cancelSyncReadZcl(const zcl::ZclRequestResponseMap& zclReqResMap) {
    {
        std::lock_guard<std::mutex> lock(zclSyncReadMutex);
        for(auto it = zclSyncReadQueue.begin(); it != zclSyncReadQueue.end(); ++it) {
            if(it->first == zclReqResMap) {
                LOG("Canceled request %d", it->first.transactionSequenceNumber.value_or(0));
                it->second.set_exception(std::make_exception_ptr(std::runtime_error("Canceled")));
                zclSyncReadQueue.erase(it);
                break;
            }
        }
    }
}