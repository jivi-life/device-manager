#pragma once

#include <sdbus-c++/sdbus-c++.h>
#include <string>
#include <map>
#include <vector>
#include <tuple>
#include "shared_core/common/client/devicemanager/dm_types.h"

namespace com::jivi {

class DeviceManager_adaptor
{
public:
    static constexpr const char* INTERFACE_NAME = "com.jivi.DeviceManager";

protected:
    DeviceManager_adaptor(sdbus::IObject& object)
        : m_object(object)
    {
    }

    DeviceManager_adaptor(const DeviceManager_adaptor&) = delete;
    DeviceManager_adaptor& operator=(const DeviceManager_adaptor&) = delete;
    DeviceManager_adaptor(DeviceManager_adaptor&&) = delete;
    DeviceManager_adaptor& operator=(DeviceManager_adaptor&&) = delete;

    ~DeviceManager_adaptor() = default;

    void registerAdaptor()
    {
        m_object.addVTable(
            sdbus::registerMethod("GetDeviceIdPathList")
                .withOutputParamNames("deviceIdPathList")
                .implementedAs([this](){ return this->GetDeviceIdPathList(); }),
            sdbus::registerMethod("RequestDeviceRemove")
                .withInputParamNames("deviceId", "forceRemove", "block")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const std::string& deviceId, const bool& forceRemove, const bool& block){ return this->RequestDeviceRemove(deviceId, forceRemove, block); }),
            sdbus::registerMethod("RequestSetDeviceName")
                .withInputParamNames("deviceId", "deviceName")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const std::string& deviceId, const std::string& deviceName){ return this->RequestSetDeviceName(deviceId, deviceName); }),
            sdbus::registerMethod("GetLocationList")
                .withOutputParamNames("locationList")
                .implementedAs([this](){ return this->GetLocationList(); }),
            sdbus::registerMethod("CreateLocation")
                .withInputParamNames("value")
                .withOutputParamNames("locationId", "resultCode")
                .implementedAs([this](const std::string& value){ return this->CreateLocation(value); }),
            sdbus::registerMethod("UpdateLocation")
                .withInputParamNames("locationId", "value")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const uint64_t& locationId, const std::string& value){ return this->UpdateLocation(locationId, value); }),
            sdbus::registerMethod("DeleteLocation")
                .withInputParamNames("locationId")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const uint64_t& locationId){ return this->DeleteLocation(locationId); }),
            sdbus::registerSignal("DeviceAdded").withParameters<std::string, std::string>("deviceId", "devicePath"),
            sdbus::registerSignal("DeviceRemoved").withParameters<std::string, std::string>("deviceId", "devicePath")
        ).forInterface(INTERFACE_NAME);
    }

public:
    void emitDeviceAdded(const std::string& deviceId, const std::string& devicePath)
    {
        m_object.emitSignal("DeviceAdded").onInterface(INTERFACE_NAME).withArguments(deviceId, devicePath);
    }

    void emitDeviceRemoved(const std::string& deviceId, const std::string& devicePath)
    {
        m_object.emitSignal("DeviceRemoved").onInterface(INTERFACE_NAME).withArguments(deviceId, devicePath);
    }

private:
    virtual std::map<std::string, std::string> GetDeviceIdPathList() = 0;
    virtual int32_t RequestDeviceRemove(const std::string& deviceId, const bool& forceRemove, const bool& block) = 0;
    virtual int32_t RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) = 0;
    virtual std::vector<dm_client::LocationInfo> GetLocationList() = 0;
    virtual std::tuple<uint64_t, int32_t> CreateLocation(const std::string& value) = 0;
    virtual int32_t UpdateLocation(const uint64_t& locationId, const std::string& value) = 0;
    virtual int32_t DeleteLocation(const uint64_t& locationId) = 0;

private:
    sdbus::IObject& m_object;
};

} // namespace com::jivi
