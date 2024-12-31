#ifndef DBUS_RECEIVER_H
#define DBUS_RECEIVER_H

#include "dbus/DeviceManager_adapter.h"
#include "controller/ZigbeeController.h"
#include <vector>
#include <string>
#include <iostream>

class DBusReceiver : public com::jibi::DeviceManager_adaptor
{
public:
    DBusReceiver(sdbus::IObject& object, ZigbeeController& controller);
private:
    // D-Bus 메서드 구현
    std::vector<std::string> GetDeviceList() override;
    void StartZigbeePermitJoin() override;
    bool RemoveDevice(const std::string& deviceId) override;
    bool SetDevice(const std::string& deviceId, const std::string& feature, const std::string& value) override;
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) override;
    void TestRequestZcl(const int32_t& deviceId, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) override;

    ZigbeeController& zigbeeController;
    std::vector<std::string> devices_;
};

#endif // DBUS_RECEIVER_H