#include "dbus/DBusReceiver.h"

DBusReceiver::DBusReceiver(sdbus::IObject& object, DeviceController* deviceController): com::jibi::DeviceManager_adaptor(object), _deviceController(deviceController)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}

std::vector<std::string> DBusReceiver::GetDeviceIdList() {
    return _deviceController->getDeviceIdList();
}

void DBusReceiver::StartZigbeePermitJoin(const int32_t& time) {
    LOG("Try Start Zigbee permit join. (time: %d)", time);
    _deviceController->startZigbeePermitJoin(time);
}

void DBusReceiver::StopZigbeePermitJoin() {
    LOG("Stop Zigbee permit join.");
    _deviceController->stopZigbeePermitJoin();
}

bool DBusReceiver::RemoveDevice(const std::string& deviceId) {
    LOG("Remove device %s.", deviceId.c_str());
    return false;
}

int32_t DBusReceiver::SetDevice(const std::string& deviceId, const std::string& requestJson) {
    LOG("Setting device %s with payload %s.", deviceId.c_str(), requestJson.c_str());
    // Device set 요청
    return _deviceController->setDevice(deviceId, requestJson);
}

void DBusReceiver::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    // FOR TEST: 테스트 요청 로직
}

void DBusReceiver::TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) {
    // FOR TEST: 테스트 요청 로직
}

