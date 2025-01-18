#include "dbus/DBusSender.h"

DBusSender* DBusSender::_instance = nullptr;
bool DBusSender::_isInitialized = false;

void DBusSender::initialize(sdbus::IObject& object) {
    if (!_isInitialized) {
        _instance = new DBusSender(object);
        _isInitialized = true;
    }
}

DBusSender& DBusSender::getInstance() {
    if (!_isInitialized) {
        throw std::runtime_error("DBusSender not initialized. Call initialize() first.");
    }
    return *_instance;
}

DBusSender::DBusSender(sdbus::IObject& object)
    : com::jibi::DeviceManager::Signal_adaptor(object)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}

void DBusSender::EmitDeviceAdded(const std::string& deviceId) {
    LOG("EmitDeviceAdded: %s", deviceId.c_str());
    emitDeviceAdded(deviceId);
}

void DBusSender::EmitDeviceRemoved(const std::string& deviceId) {
    LOG("EmitDeviceRemoved: %s", deviceId.c_str());
    emitDeviceRemoved(deviceId);
}

void DBusSender::EmitPermitJoinStarted(const int32_t& time) {
    LOG("EmitPermitJoinStarted: %d", time);
    emitPermitJoinStarted(time);
}

void DBusSender::EmitPermitJoinEnded() {
    LOG("EmitPermitJoinEnded");
    emitPermitJoinEnded();
}
