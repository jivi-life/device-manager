#pragma once

#include <sdbus-c++/sdbus-c++.h>
#include <string>
#include <map>
#include <vector>
#include <tuple>
#include "jivi_core/common/client/devicemanager/dm_types.h"

namespace com::jivi::DeviceManager {

class Device_adaptor
{
public:
    static constexpr const char* INTERFACE_NAME = "com.jivi.DeviceManager.Device";

protected:
    Device_adaptor(sdbus::IObject& object)
        : m_object(object)
    {
    }

    Device_adaptor(const Device_adaptor&) = delete;
    Device_adaptor& operator=(const Device_adaptor&) = delete;
    Device_adaptor(Device_adaptor&&) = delete;
    Device_adaptor& operator=(Device_adaptor&&) = delete;

    ~Device_adaptor() = default;

    void registerAdaptor()
    {
        m_object.addVTable(
            sdbus::registerMethod("GetInfo")
                .withInputParamNames("locale")
                .withOutputParamNames("deviceInfo")
                .implementedAs([this](const std::string& locale){ return this->GetInfo(locale); }),
            sdbus::registerMethod("GetEndpointIdPathList")
                .withOutputParamNames("endpointIdPathList")
                .implementedAs([this](){ return this->GetEndpointIdPathList(); }),
            sdbus::registerMethod("SetName")
                .withInputParamNames("deviceName")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const std::string& deviceName){ return this->SetName(deviceName); }),
            sdbus::registerMethod("GetName")
                .withOutputParamNames("deviceName", "resultCode")
                .implementedAs([this](){ return this->GetName(); }),
            sdbus::registerMethod("GetLocation")
                .withOutputParamNames("locationId", "resultCode")
                .implementedAs([this](){ return this->GetLocation(); }),
            sdbus::registerMethod("SetLocation")
                .withInputParamNames("locationId")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const uint64_t& locationId){ return this->SetLocation(locationId); }),
            sdbus::registerSignal("NameChanged").withParameters<std::string>("deviceName"),
            sdbus::registerSignal("LocationChanged").withParameters<uint64_t>("locationId")
        ).forInterface(INTERFACE_NAME);
    }

public:
    void emitNameChanged(const std::string& deviceName)
    {
        m_object.emitSignal("NameChanged").onInterface(INTERFACE_NAME).withArguments(deviceName);
    }

    void emitLocationChanged(const uint64_t& locationId)
    {
        m_object.emitSignal("LocationChanged").onInterface(INTERFACE_NAME).withArguments(locationId);
    }

private:
    virtual dm_client::DeviceInfo GetInfo(const std::string& locale) = 0;
    virtual std::map<std::string, std::string> GetEndpointIdPathList() = 0;
    virtual int32_t SetName(const std::string& deviceName) = 0;
    virtual std::tuple<std::string, int32_t> GetName() = 0;
    virtual std::tuple<uint64_t, int32_t> GetLocation() = 0;
    virtual int32_t SetLocation(const uint64_t& locationId) = 0;

private:
    sdbus::IObject& m_object;
};

} // namespace com::jivi::DeviceManager
