#pragma once

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "jivi_core/client/insightservice/InsightServiceClient.h"

class DeviceBase;

/**
 * Insight 분석 요청을 단일 백그라운드 워커에서 순차 처리하는 싱글톤.
 *
 * 인터뷰 완료 시 MQTT 콜백 스레드는 RequestInsightServiceTrans()로 요청만 큐에 넣고 즉시 반환한다.
 * 실제 InsightServiceClient 호출(블로킹)은 워커 스레드가 담당하므로 z2m 메시지 처리를
 * 막지 않는다.
 *
 * 우선순위: 1차 요청(번역+이름추천, insighting->ready)은 high 큐, 2차 요청
 * (expose priority, ready->done)은 low 큐. 워커는 high를 먼저 비운다. 실행 중인
 * 작업은 선점하지 않는다. 1차 완료 시 같은 기기의 2차 요청을 자동 연쇄한다.
 */
class InsightManager {
public:
    using DeviceResolver = std::function<std::shared_ptr<DeviceBase>(const std::string&)>;

    static InsightManager& GetInstance() {
        static InsightManager instance;
        return instance;
    }
    ~InsightManager();

    InsightManager(const InsightManager&) = delete;
    InsightManager& operator=(const InsightManager&) = delete;

    // deviceId -> 살아있는 device 조회기. (블로킹 호출 후 재조회에 사용)
    void SetDeviceResolver(DeviceResolver resolver);

    // 1차 분석 요청을 high 우선순위 큐에 넣는다. (즉시 반환)
    void RequestInsightServiceTrans(const std::string& deviceId);

    // 2차 분석 요청을 low 우선순위 큐에 넣는다. (즉시 반환)
    // 재시작 복원 시 ready 상태(1차 완료, 2차 미완) 기기를 이어서 진행할 때 사용한다.
    void RequestInsightServiceExposePrty(const std::string& deviceId);

private:
    InsightManager();

    void worker();

    insight_client::InsightServiceClient _client;

    std::mutex                _mutex;
    std::condition_variable   _cv;
    std::deque<std::string>   _highQueue; // 1차 요청 대기열
    std::deque<std::string>   _lowQueue;  // 2차 요청 대기열
    std::atomic<bool>         _running{true};
    std::thread               _worker;

    DeviceResolver            _resolver;  // _mutex로 보호
};
