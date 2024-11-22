#include "adapter/SerialPort.h"


SerialPort::SerialPort(const std::string& portName, unsigned int baudRate) 
    : portName(portName), baudRate(baudRate), fileDescriptor(-1) {
        LOG("SerialPort Created. Port: %s, Baudrate: %d", portName.c_str(), baudRate);
    }

SerialPort::~SerialPort() {
    stopBackgroundThread();
    if (fileDescriptor != -1) {
        close();
    }
}

bool SerialPort::open() {
    LOG("Trying to open serial port: %s", portName.c_str());
    fileDescriptor = ::open(portName.c_str(), O_RDWR | O_NOCTTY | O_SYNC);
    if (fileDescriptor == -1) {
        LOG("Error opening serial port: %s", strerror(errno));
        return false;
    }

    struct termios tty;
    memset(&tty, 0, sizeof tty);
    if (tcgetattr(fileDescriptor, &tty) != 0) {
        LOG("Error from tcgetattr: %s", strerror(errno));
        return false;
    }

    cfsetospeed(&tty, baudRate);
    cfsetispeed(&tty, baudRate);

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
        LOG("Error from tcsetattr: %s", strerror(errno));
        return false;
    }

    LOG("Serial port opened. Trying to start background thread");
    startBackgroundThread();

    return true;
}

void SerialPort::close() {
    if (fileDescriptor != -1) {
        ::close(fileDescriptor);
        fileDescriptor = -1;
    }
}

bool SerialPort::isOpen() const {
    return fileDescriptor != -1;
}

std::vector<uint8_t> SerialPort::read() {
    if (fileDescriptor == -1) {
        throw std::runtime_error("Serial port not open");
    }

    std::vector<uint8_t> buffer(1024);

    int bytesRead = ::read(fileDescriptor, buffer.data(), 1024);
    if (bytesRead < 0) {
        LOG("Error reading from serial port: %s", strerror(errno));
        buffer.resize(0);
    }else{
        buffer.resize(bytesRead);
    }
    return buffer;
}

int SerialPort::write(const std::vector<uint8_t> buffer) {
    if (fileDescriptor == -1) {
        throw std::runtime_error("Serial port not open");
    }

    int bytesWritten = ::write(fileDescriptor, buffer.data(), buffer.size());
    if (bytesWritten < 0) {
        LOG("Error writing to serial port: %s", strerror(errno));
    }

    LOG("Wrote %d bytes to serial port", bytesWritten);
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
                int receivedSubsystem = responseData[2] - zstack::Type::SRSP;
                int receivedId = responseData[3];
                auto requestKey = std::make_pair(receivedSubsystem, receivedId);
                LOG("Find reqestMap: %d, %d", receivedSubsystem, receivedId);

                {
                    std::lock_guard<std::mutex> lock(queueMutex);
                    auto it = requestMap.find(requestKey);
                    if (it != requestMap.end()) {
                        it->second.set_value(responseData);
                        requestMap.erase(it);
                    }
                }
                // FOR TEST : 모든 수신 메세지 출력.
                std::stringstream ss;
                for (const auto& byte : responseData) {
                    ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << " ";
                }
                std::string commandStr = ss.str();
                LOG("Received data: %s", commandStr.c_str());
            } else {
                LOG("Error reading from serial port");
            }
        } else if (result < 0) {
            LOG("Error in select(): %s", strerror(errno));
            break;
        }
    }
}

void SerialPort::startBackgroundThread() {
    if (!readThread.joinable()) {
        keepReading = true;
        LOG("Start background thread");
        readThread = std::thread(&SerialPort::backgroundRead, this);
    }
}

void SerialPort::stopBackgroundThread() {
    keepReading = false;
    if (readThread.joinable()) {
        readThread.join();
    }
}



std::future<std::vector<uint8_t>> SerialPort::startAsyncRead(uint8_t expectedType, uint8_t expectedId, int timeout) {
    std::promise<std::vector<uint8_t>> promise;
    std::future<std::vector<uint8_t>> future = promise.get_future();

    auto requestKey = std::make_pair(expectedType, expectedId);

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        // 요청 추가
        requestMap[requestKey] = std::move(promise);
    }

    // 타임아웃 처리
    std::thread([this, requestKey, timeout]() {
        std::this_thread::sleep_for(std::chrono::seconds(timeout));
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            auto it = requestMap.find(requestKey);
            if (it != requestMap.end()) {
                // 타임아웃 발생 시 예외 설정 및 요청 삭제
                LOG("Timeout exceeded for request %d, %d", requestKey.first, requestKey.second);
                it->second.set_exception(std::make_exception_ptr(std::runtime_error("Timeout exceeded")));
                requestMap.erase(it);
            }
        }
    }).detach();

    return future;
}