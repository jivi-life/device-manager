#pragma once

#include <sdbus-c++/sdbus-c++.h>
#include <string>
#include <map>
#include <tuple>
#include "jivi_core/common/client/devicemanager/dm_types.h"

namespace com::jivi::DeviceManager {

class Endpoint_adaptor
{
public:
    static constexpr const char* INTERFACE_NAME = "com.jivi.DeviceManager.Endpoint";

protected:
    Endpoint_adaptor(sdbus::IObject& object)
        : m_object(object)
    {
    }

    Endpoint_adaptor(const Endpoint_adaptor&) = delete;
    Endpoint_adaptor& operator=(const Endpoint_adaptor&) = delete;
    Endpoint_adaptor(Endpoint_adaptor&&) = delete;
    Endpoint_adaptor& operator=(Endpoint_adaptor&&) = delete;

    ~Endpoint_adaptor() = default;

    void registerAdaptor()
    {
        m_object.addVTable(
            sdbus::registerMethod("GetInfo")
                .withInputParamNames("locale")
                .withOutputParamNames("endpointInfo")
                .implementedAs([this](const std::string& locale){ return this->GetInfo(locale); }),
            sdbus::registerMethod("GetState")
                .withOutputParamNames("endpointState")
                .implementedAs([this](){ return this->GetState(); }),
            sdbus::registerMethod("SetState")
                .withInputParamNames("state")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const std::map<std::string, sdbus::Variant>& state){ return this->SetState(state); }),
            sdbus::registerMethod("SetName")
                .withInputParamNames("deviceName")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const std::string& deviceName){ return this->SetName(deviceName); }),
            sdbus::registerMethod("GetName")
                .withOutputParamNames("deviceName", "resultCode")
                .implementedAs([this](){ return this->GetName(); }),
            sdbus::registerSignal("StateNotify").withParameters<std::map<std::string, sdbus::Variant>>("state"),
            sdbus::registerSignal("NameChanged").withParameters<std::string>("deviceName")
        ).forInterface(INTERFACE_NAME);
    }

public:
    void emitStateNotify(const std::map<std::string, sdbus::Variant>& state)
    {
        m_object.emitSignal("StateNotify").onInterface(INTERFACE_NAME).withArguments(state);
    }

    void emitNameChanged(const std::string& deviceName)
    {
        m_object.emitSignal("NameChanged").onInterface(INTERFACE_NAME).withArguments(deviceName);
    }

private:
    virtual dm_client::EndpointInfoDBus GetInfo(const std::string& locale) = 0;
    virtual dm_client::EndpointStateDBus GetState() = 0;
    virtual int32_t SetState(const std::map<std::string, sdbus::Variant>& state) = 0;
    virtual int32_t SetName(const std::string& deviceName) = 0;
    virtual std::tuple<std::string, int32_t> GetName() = 0;

private:
    sdbus::IObject& m_object;
};

} // namespace com::jivi::DeviceManager
