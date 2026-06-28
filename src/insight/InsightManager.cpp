#include "insight/InsightManager.h"

#include "device/DeviceBase.h"
#include "jivi_core/common/util/log.h"

InsightManager::InsightManager()
{
    _worker = std::thread(&InsightManager::worker, this);
}

InsightManager::~InsightManager()
{
    _running = false;
    _cv.notify_all();
    if (_worker.joinable())
        _worker.join();
}

void InsightManager::SetDeviceResolver(DeviceResolver resolver)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _resolver = std::move(resolver);
}

void InsightManager::RequestInsightServiceTrans(const std::string& deviceId)
{
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _highQueue.push_back(deviceId);
    }
    _cv.notify_one();
}

void InsightManager::RequestInsightServiceExposePrty(const std::string& deviceId)
{
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _lowQueue.push_back(deviceId);
    }
    _cv.notify_one();
}

void InsightManager::worker()
{
    while (_running) {
        std::string deviceId;
        bool isPhase1 = false;
        DeviceResolver resolver;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _cv.wait(lock, [this] {
                return !_highQueue.empty() || !_lowQueue.empty() || !_running;
            });
            if (!_running && _highQueue.empty() && _lowQueue.empty())
                break;

            // high(1차) 우선. high가 비었을 때만 low(2차) 처리.
            if (!_highQueue.empty()) {
                deviceId = std::move(_highQueue.front());
                _highQueue.pop_front();
                isPhase1 = true;
            } else {
                deviceId = std::move(_lowQueue.front());
                _lowQueue.pop_front();
                isPhase1 = false;
            }
            resolver = _resolver;
        }

        // 블로킹 호출 (워커 스레드 단독). _client는 다른 스레드와 공유되지 않는다.
        if (isPhase1)
            _client.RequestDeviceInfoTranslation(deviceId);
        else
            _client.RequestExposePriority(deviceId);

        // 블로킹 동안 기기가 제거됐을 수 있으므로 호출 후 재조회한다.
        std::shared_ptr<DeviceBase> device = resolver ? resolver(deviceId) : nullptr;
        if (!device) {
            // 제거된 기기: 결과 폐기, 2차 연쇄도 하지 않는다.
            continue;
        }

        if (isPhase1) {
            device->OnInsightServiceTransDone(); // -> ready
            // 1차 완료 시 같은 기기의 2차 요청을 low 큐에 연쇄.
            {
                std::lock_guard<std::mutex> lock(_mutex);
                _lowQueue.push_back(deviceId);
            }
            _cv.notify_one();
        } else {
            device->OnInsightServiceExposePrtyDone(); // -> done
        }
    }
}
