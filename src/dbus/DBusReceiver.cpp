#include "dbus/DBusReceiver.h"

DBusReceiver::DBusReceiver(sdbus::IObject& object, ZigbeeController& controller)
    : com::jibi::DeviceManager_adaptor(object)
    , zigbeeController(controller)
{
    registerAdaptor(); // D-Bus 어댑터 등록
}

std::vector<std::string> DBusReceiver::GetDeviceList() {
    return devices_;
}

void DBusReceiver::StartZigbeePermitJoin() {
    std::cout << "Zigbee permit join started." << std::endl;
    // Permit join 활성화 로직
    zigbeeController.StartPermitJoin();
}

bool DBusReceiver::RemoveDevice(const std::string& deviceId) {
    auto it = std::find(devices_.begin(), devices_.end(), deviceId);
    if (it != devices_.end()) {
        devices_.erase(it);
        return true;
    }
    return false;
}

bool DBusReceiver::SetDevice(const std::string& deviceId, const std::string& feature, const std::string& value) {
    std::cout << "Setting feature '" << feature << "' to value '" << value << "' for device " << deviceId << "." << std::endl;
    // 설정 로직
    return true;
}

void DBusReceiver::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    // FOR TEST: 테스트 요청 로직
    zigbeeController.TestRequest(subsystem, command, request);
}

void DBusReceiver::TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) {
    // FOR TEST: 테스트 요청 로직
    zigbeeController.TestRequestZcl(deviceNwkAddr, endpointId, clusterName, commandName, payload);
}
