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
void DBusSender::EmitNewDeviceAdded(const std::string& deviceInfoJson) {
    LOG("EmitNewDeviceAdded: %s", deviceInfoJson.c_str());
    emitNewDeviceAdded(deviceInfoJson);
}
void DBusSender::EmitDeviceRemoved(const std::string& deviceId) {
    LOG("EmitDeviceRemoved: %s", deviceId.c_str());
    emitDeviceRemoved(deviceId);
}
void DBusSender::EmitDeviceRenamed(const std::string& deviceId, const std::string& deviceName) {
    LOG("EmitDeviceRenamed: %s, %s", deviceId.c_str(), deviceName.c_str());
    emitDeviceRenamed(deviceId, deviceName);
}
void DBusSender::EmitDeviceState(const std::string& deviceId, const std::string& deviceStateJson) {
    LOG("EmitDeviceState: %s, %s", deviceId.c_str(), deviceStateJson.c_str());
    emitDeviceState(deviceId, deviceStateJson);
}
void DBusSender::EmitDeviceStateChanged(const std::string& deviceId, const std::string& deviceStateJson) {
    LOG("EmitDeviceStateChanged: %s, %s", deviceId.c_str(), deviceStateJson.c_str());
    emitDeviceStateChanged(deviceId, deviceStateJson);
}
void DBusSender::EmitZigbeePermitjoinCountdown(const int32_t& permitjoinCountdownSec) {
    LOG("EmitZigbeePermitjoinCountdown: %d", permitjoinCountdownSec);
    emitZigbeePermitjoinCountdown(permitjoinCountdownSec);
}
void DBusSender::EmitMatterPermitjoinCountdown(const int32_t& permitjoinCountdownSec) {
    LOG("EmitMatterPermitjoinCountdown: %d", permitjoinCountdownSec);
    emitMatterPermitjoinCountdown(permitjoinCountdownSec);
}
void DBusSender::EmitZigbeeState(const bool& state) {
    LOG("EmitZigbeeState: %d", state);
    emitZigbeeState(state);
}
void DBusSender::EmitMatterState(const bool& state) {
    LOG("EmitMatterState: %d", state);
    emitMatterState(state);
}