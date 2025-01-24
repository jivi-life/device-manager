#ifndef DBUSSENDER_H
#define DBUSSENDER_H

#include "dbus/DBus_Signal_adapter.h"
#include "util/log.h"

class DBusSender : public com::jibi::DeviceManager::Signal_adaptor {
public:
    // 초기화
    static void initialize(sdbus::IObject& object);
    static DBusSender& getInstance();
    
    // 싱글톤 패턴을 위한 복사/이동 생성자와 대입 연산자 삭제
    DBusSender(const DBusSender&) = delete;
    DBusSender& operator=(const DBusSender&) = delete;
    DBusSender(DBusSender&&) = delete;
    DBusSender& operator=(DBusSender&&) = delete;
    
    void EmitNewDeviceAdded(const std::string& deviceInfoJson);
    void EmitDeviceRemoved(const std::string& deviceId);
    void EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName);
    void EmitDeviceState(const std::string& deviceId, const std::string& deviceStateJson);
    void EmitDeviceStateChanged(const std::string& deviceId, const std::string& deviceStateJson);
    void EmitZigbeePermitjoinCountdown(const int32_t& permitjoinCountdownSec);
    void EmitMatterPermitjoinCountdown(const int32_t& permitjoinCountdownSec);
    void EmitZigbeeState(const bool& state);
    void EmitMatterState(const bool& state);

private:
    DBusSender(sdbus::IObject& object);
    static DBusSender* _instance;
    static bool _isInitialized;
};

#endif // DBUSSENDER_H