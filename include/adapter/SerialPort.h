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
#include <algorithm>
#include <atomic>
#include "util/log.h"
#include "util/utils.h"
#include "zigbeespec/zstack.h"
#include "zigbeespec/zcl.h"
#include "adapter/MTResponse.h"
#include "controller/device/ZCLFrameResponse.h"

class SerialPort {
public:
    SerialPort(const std::string& portName, unsigned int baudRate);
    ~SerialPort();

    bool open();

    std::vector<uint8_t> read();
    int write(const std::vector<uint8_t> buffer);

    std::future<MTResponse> startSyncRead(uint8_t expectedType, uint8_t expectedId, int timeout = 5);
    std::future<MTResponse> startSyncReadZcl(const zcl::ZclRequestResponseMap& zclReqResMap);
    void cancelSyncRead(uint8_t expectedType, uint8_t expectedId);
    void cancelSyncReadZcl(const zcl::ZclRequestResponseMap& zclReqResMap);

    using CallbackType = std::function<void(const MTResponse&)>;
    void setAdapterCallback(CallbackType callback);

private:
    std::string portName;
    unsigned int baudRate;
    int fileDescriptor;

    // SerialPort로 들어온 데이터를 읽는 쓰레드용 변수들
    std::thread readThread;
    std::atomic<bool> keepReading{true};
    void backgroundRead(); // 단일 쓰레드에서 데이터를 읽는 함수
    void startBackgroundThread(); // 백그라운드 쓰레드 시작
    void stopBackgroundThread(); // 백그라운드 쓰레드 종료

    // z-stack 동기 요청 응답
    std::mutex syncReadMutex;
    std::map<std::pair<uint8_t, uint8_t>, std::promise<MTResponse>> syncReadQueue;
    bool respondToSyncRead(const std::vector<uint8_t>& responseData);
    // ZCL 동기 요청 응답
    std::mutex zclSyncReadMutex;
    std::map<zcl::ZclRequestResponseMap, std::promise<MTResponse>> zclSyncReadQueue;
    bool respondToZclSyncRead(const std::vector<uint8_t>& responseData);

    // Adapter callback을 처리하는 쓰레드용 변수들
    CallbackType adapterCallback; // Adapter callback 함수
    std::queue<std::vector<uint8_t>> callbackDataQueue;
    std::mutex callbackDataMutex;
    std::condition_variable callbackDataCondition;
    std::thread callbackProcessThread;
    std::atomic<bool> keepCallbackProcessing{true};
    void processCallbackQueuedData(); // 큐에 쌓인 데이터를 처리하는 함수
    void startCallbackProcessThread(); // 처리 스레드 시작
    void stopCallbackProcessThread(); // 처리 스레드 종료

    // FOR TEST
    void printData(const std::string& RSType, const std::vector<uint8_t>& data);
};

#endif // SERIALPORT_H