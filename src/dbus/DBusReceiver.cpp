#include "dbus/DBusReceiver.h"

DBusReceiver::DBusReceiver(sdbus::IObject& object, DeviceController* deviceController): com::jibi::DeviceManager::Method_adaptor(object), _deviceController(deviceController)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}
std::vector<sdbus::Struct<std::string, std::string>> DBusReceiver::GetDeviceList() {

}
std::string DBusReceiver::GetDeviceInfo(const std::string& deviceId) {
    return 0;
}
int32_t DBusReceiver::SetDevice(const std::string& deviceId, const std::string& requestJson) {
    return _deviceController->setDevice(deviceId, requestJson);
}
int32_t DBusReceiver::RequestDeviceRemove(const std::string& deviceId) {
    return 0;
}
int32_t DBusReceiver::RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) {
    return 0;
}
int32_t DBusReceiver::RequestZigbeePermitJoin() {
    _deviceController->startZigbeePermitJoin(30);
    return 0;
}
int32_t DBusReceiver::RequestZigbeePermitJoinStop() {
    _deviceController->stopZigbeePermitJoin();
    return 0;
}
int32_t DBusReceiver::RequestMatterPermitJoin() {
    // _deviceController->startMatterPermitJoin();
    return 0;
}
int32_t DBusReceiver::RequestMatterPermitJoinStop() {
    // _deviceController->stopMatterPermitJoin();
    return 0;
}