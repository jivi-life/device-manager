#include "dbus/DBusReceiver.h"

DBusReceiver::DBusReceiver(sdbus::IObject& object, DeviceController* deviceController): com::jibi::DeviceManager::Method_adaptor(object), _deviceController(deviceController)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}
std::map<std::string, std::string> DBusReceiver::GetDeviceList() {
    return _deviceController->getDeviceIdNameList();
}
std::string DBusReceiver::GetDeviceInfo(const std::string& deviceId) {
    return _deviceController->getDeviceInfoJson(deviceId).dump();
}
int32_t DBusReceiver::SetDevice(const std::string& deviceId, const std::string& requestJson) {
    return _deviceController->setDevice(deviceId, requestJson);
}
int32_t DBusReceiver::RequestDeviceRemove(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    return _deviceController->removeDevice(deviceId, forceRemove, block);
}
int32_t DBusReceiver::RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    return _deviceController->setDeviceName(deviceId, deviceName);
}
int32_t DBusReceiver::RequestZigbeePermitJoin(const int32_t& time) {
    return _deviceController->startZigbeePermitJoin(time);
}
int32_t DBusReceiver::RequestZigbeePermitJoinStop() {
    return _deviceController->stopZigbeePermitJoin();
}
int32_t DBusReceiver::RequestMatterPermitJoin(const int32_t& time) {
    return _deviceController->startMatterPermitJoin(time);
}
int32_t DBusReceiver::RequestMatterPermitJoinStop() {
    return _deviceController->stopMatterPermitJoin();
}