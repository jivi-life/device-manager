#ifndef DBUSSENDER_H
#define DBUSSENDER_H

#include "dbus/Signal_adapter.h"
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
    
    void EmitDeviceAdded(const std::string& deviceId);
    void EmitDeviceRemoved(const std::string& deviceId);
    void EmitPermitJoinStarted(const int32_t& time);
    void EmitPermitJoinEnded();

private:
    DBusSender(sdbus::IObject& object);
    static DBusSender* _instance;
    static bool _isInitialized;
};

#endif // DBUSSENDER_H