#include "dbus/DBusSender.h"

sdbus::IObject* DBusSender::_object = nullptr;
bool DBusSender::_isInitialized = false;

void DBusSender::initialize(sdbus::IObject& object) {
    if (!_isInitialized) {
        _object = &object;
        _isInitialized = true;
    }
}

DBusSender& DBusSender::getInstance() {
    if (!_isInitialized) {
        throw std::runtime_error("DBusSender not initialized");
    }
    
    static DBusSender instance(*_object);
    return instance;
}

DBusSender::DBusSender(sdbus::IObject& object)
    : com::jibi::DeviceManager::Signal_adaptor(object)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}
void DBusSender::EmitDeviceAdded(const std::string& deviceInfoJson) {
    LOG("EmitDeviceAdded: %s", deviceInfoJson.c_str());
    emitDeviceAdded(deviceInfoJson);
}
void DBusSender::EmitDeviceInfoUpdated(const std::string& deviceInfoJson) {
    LOG("EmitDeviceInfoUpdated: %s", deviceInfoJson.c_str());
    emitDeviceInfoUpdated(deviceInfoJson);
}
void DBusSender::EmitDeviceRemoved(const std::string& deviceId) {
    LOG("EmitDeviceRemoved: %s", deviceId.c_str());
    emitDeviceRemoved(deviceId);
}
void DBusSender::EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName) {
    LOG("EmitDeviceRenamed: %s, %s", deviceId.c_str(), deviceName.c_str());
    emitDeviceRenamed(deviceId, deviceName);
}
void DBusSender::EmitDeviceStateNotify(const std::string& deviceId, const std::string& deviceStateJson) {
    LOG("EmitDeviceStateNotify: %s, %s", deviceId.c_str(), deviceStateJson.c_str());
    emitDeviceStateNotify(deviceId, deviceStateJson);
}
void DBusSender::EmitDeviceStateChanged(const std::string& deviceId, const std::string& deviceStateJson) {
    LOG("EmitDeviceStateChanged: %s, %s", deviceId.c_str(), deviceStateJson.c_str());
    emitDeviceStateChanged(deviceId, deviceStateJson);
}
void DBusSender::EmitZigbeePermitJoinCountdown(const int32_t& permitJoinCountdownSec) {
    LOG("EmitZigbeePermitJoinCountdown: %d", permitJoinCountdownSec);
    emitZigbeePermitJoinCountdown(permitJoinCountdownSec);
}
void DBusSender::EmitMatterPermitJoinCountdown(const int32_t& permitJoinCountdownSec) {
    LOG("EmitMatterPermitJoinCountdown: %d", permitJoinCountdownSec);
    emitMatterPermitJoinCountdown(permitJoinCountdownSec);
}
void DBusSender::EmitZigbeeStateChanged(const bool& state) {
    LOG("EmitZigbeeStateChanged: %d", state);
    emitZigbeeStateChanged(state);
}
void DBusSender::EmitMatterStateChanged(const bool& state) {
    LOG("EmitMatterStateChanged: %d", state);
    emitMatterStateChanged(state);
}