#include "dbus/DBusSender.h"

DBusSender::DBusSender(sdbus::IObject& object)
    : com::jibi::DeviceManager::Signal_adaptor(object)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}

void DBusSender::EmitDeviceAdded(const std::string& deviceId) {
    emitDeviceAdded(deviceId);
}

void DBusSender::EmitDeviceRemoved(const std::string& deviceId) {
    emitDeviceRemoved(deviceId);
}