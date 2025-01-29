#ifndef DBUS_RECEIVER_H
#define DBUS_RECEIVER_H

#include "dbus/DBus_Method_adapter.h"
#include <vector>
#include <string>
#include <iostream>
#include "util/log.h"
#include "util/json.h"
#include "dbus/dbus.h"
#include "controller/DeviceManager.h"
class DBusReceiver : public com::jibi::DeviceManager::Method_adaptor
{
public:
    DBusReceiver(sdbus::IObject& object, DeviceManager* deviceManager);
private:
    // D-Bus 메서드 구현
    std::map<std::string, std::string> GetDeviceIdNameList() override;
    std::string GetDeviceInfo(const std::string& deviceIdOrName) override;
    int32_t RequestSetDevice(const std::string& deviceIdOrName, const std::string& requestJson) override;
    int32_t RequestDeviceRemove(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block) override;
    int32_t RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) override;
    int32_t RequestZigbeePermitJoin(const int32_t& time) override;
    int32_t RequestZigbeePermitJoinStop() override;
    int32_t RequestMatterPermitJoin(const int32_t& time) override;
    int32_t RequestMatterPermitJoinStop() override;

    DeviceManager* _deviceManager;
};

#endif // DBUS_RECEIVER_H