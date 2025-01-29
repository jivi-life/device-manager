#include "dbus/DBusReceiver.h"

DBusReceiver::DBusReceiver(sdbus::IObject& object, DeviceManager* deviceManager): com::jibi::DeviceManager::Method_adaptor(object), _deviceManager(deviceManager)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}
std::map<std::string, std::string> DBusReceiver::GetDeviceIdNameList() {
    return _deviceManager->getDeviceIdNameMap();
}
std::string DBusReceiver::GetDeviceInfo(const std::string& deviceId) {
    return _deviceManager->getDeviceInfoJson(deviceId).dump();
}
int32_t DBusReceiver::RequestSetDevice(const std::string& deviceId, const std::string& requestJson) {
    return _deviceManager->requestSetDevice(deviceId, requestJson);
}
int32_t DBusReceiver::RequestDeviceRemove(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    return _deviceManager->removeDevice(deviceId, forceRemove, block);
}
int32_t DBusReceiver::RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    return _deviceManager->setDeviceName(deviceId, deviceName);
}
int32_t DBusReceiver::RequestZigbeePermitJoin(const int32_t& time) {
    return _deviceManager->startZigbeePermitJoin(time);
}
int32_t DBusReceiver::RequestZigbeePermitJoinStop() {
    return _deviceManager->stopZigbeePermitJoin();
}
int32_t DBusReceiver::RequestMatterPermitJoin(const int32_t& time) {
    return _deviceManager->startMatterPermitJoin(time);
}
int32_t DBusReceiver::RequestMatterPermitJoinStop() {
    return _deviceManager->stopMatterPermitJoin();
}