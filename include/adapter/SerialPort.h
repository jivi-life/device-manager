#ifndef SERIALPORT_H
#define SERIALPORT_H

#include <string>
#include <vector>
#include <future>
#include <queue>
#include <map>
#include <thread>
#include <iostream>
#include <stdexcept>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include "util/log.h"
#include <algorithm>
#include "zigbeespec/zstack.h"
#include "util/utils.h"

class SerialPort {
public:
    SerialPort(const std::string& portName, unsigned int baudRate);
    ~SerialPort();

    bool open();

    std::vector<uint8_t> read();
    int write(const std::vector<uint8_t> buffer);

    std::future<std::vector<uint8_t>> startSyncRead(uint8_t expectedType, uint8_t expectedId, int timeout = 5);

    using CallbackType = std::function<void(const std::vector<uint8_t>&)>;
    void setAdapterCallback(CallbackType callback);

private:
    std::string portName;
    unsigned int baudRate;
    int fileDescriptor;

    std::thread readThread;
    std::atomic<bool> keepReading{true};

    std::mutex queueMutex;
    std::condition_variable queueCondition;

    // 요청을 관리하는 큐: 요청 (type, id)와 관련된 promise 저장
    std::map<std::pair<uint8_t, uint8_t>, std::promise<std::vector<uint8_t>>> requestMap;
    void backgroundRead(); // 단일 쓰레드에서 데이터를 읽는 함수
    void startBackgroundThread(); // 백그라운드 쓰레드 시작
    void stopBackgroundThread(); // 백그라운드 쓰레드 종료

    // Adapter callback
    CallbackType adapterCallback;
    // FOR TEST
    void printData(const std::string& RSType, const std::vector<uint8_t>& data);
};

#endif // SERIALPORT_H