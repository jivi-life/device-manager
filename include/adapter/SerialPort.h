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
    SerialPort(const std::string& portName);
    ~SerialPort();

    // 시리얼 포트 열기
    bool open();

    // 시리얼 포트 쓰기
    int write(const std::vector<uint8_t> buffer);

    /**
     * @brief 요청에 대한 응답이 있을때 사용하는 함수. 동기요청의 응답 값을 받기 위한 함수로 보면 됨.
     * @param expectedType 받을 응답의 타입
     * @param expectedId 받을 응답의 ID
     * @param timeout 응답 대기 시간
     * @return std::future<MTResponse> 응답 값을 받기 위한 퓨처 객체
     */
    std::future<MTResponse> startSyncRead(uint8_t expectedType, uint8_t expectedId, int timeout = 5);
    
    /**
     * @brief ZCL 요청에 대한 응답이 있을때 사용하는 함수. ZCL동기요청의 응답 값을 받기 위한 함수로 보면 됨.
     * @param zclReqResMap ZCL 요청과 응답의 매핑 정보
     * @return std::future<MTResponse> 응답 값을 받기 위한 퓨처 객체
     */
    std::future<MTResponse> startSyncReadZcl(const zcl::ZclRequestResponseMap& zclReqResMap);

    // 동기 요청 취소
    void cancelSyncRead(uint8_t expectedType, uint8_t expectedId);
    void cancelSyncReadZcl(const zcl::ZclRequestResponseMap& zclReqResMap);

    // Adapter callback 설정. ZigbeeAdapter에서 사용하는 함수
    using CallbackType = std::function<void(const MTResponse&)>;
    void setAdapterCallback(CallbackType callback);

private:
    std::string portName;
    int fileDescriptor;

    // 시리얼 포트 읽기
    std::vector<uint8_t> read();

    // SerialPort로 들어온 수신데이터는 Thread를 사용하여 처리한다. 이때 사용하는 변수와 함수들
    std::thread readThread;
    std::atomic<bool> keepReading{true};
    void backgroundRead(); // 단일 쓰레드에서 데이터를 읽는 함수
    void startBackgroundThread(); // 백그라운드 쓰레드 시작
    void stopBackgroundThread(); // 백그라운드 쓰레드 종료

    // startSyncRead 동기 요청을 처리하기 위한 Mutex, Queue 변수와 함수.
    std::mutex syncReadMutex;
    std::map<std::pair<uint8_t, uint8_t>, std::promise<MTResponse>> syncReadQueue;
    bool respondToSyncRead(const MTResponse& responseData);
    // startSyncReadZcl ZCL 동기 요청을 처리하기 위한 Mutex, Queue 변수와 함수.
    std::mutex zclSyncReadMutex;
    std::map<zcl::ZclRequestResponseMap, std::promise<MTResponse>> zclSyncReadQueue;
    bool respondToZclSyncRead(const MTResponse& responseData);

    // Adapter callback은 Thread를 사용하여 처리한다. 이때 사용하는 변수와 함수들
    CallbackType adapterCallback; // Adapter callback 함수
    std::queue<std::vector<uint8_t>> callbackDataQueue; // Queue에 쌓아서 순차 처리
    std::mutex callbackDataMutex;
    std::condition_variable callbackDataCondition; // Queue에 데이터가 쌓일때 알림을 위한 변수
    std::thread callbackProcessThread;
    std::atomic<bool> keepCallbackProcessing{true};
    void processCallbackQueuedData(); // 큐에 쌓인 데이터를 처리하는 함수
    void startCallbackProcessThread(); // 처리 스레드 시작
    void stopCallbackProcessThread(); // 처리 스레드 종료

    // FOR TEST
    void printData(const std::string& RSType, const MTResponse& data);
};

#endif // SERIALPORT_H