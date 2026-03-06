#pragma once

#include <sdbus-c++/sdbus-c++.h>
#include <string>

namespace com::jivi::DeviceManager {

class Controller_adaptor
{
public:
    static constexpr const char* INTERFACE_NAME = "com.jivi.DeviceManager.Controller";

protected:
    Controller_adaptor(sdbus::IObject& object)
        : m_object(object)
    {
    }

    Controller_adaptor(const Controller_adaptor&) = delete;
    Controller_adaptor& operator=(const Controller_adaptor&) = delete;
    Controller_adaptor(Controller_adaptor&&) = delete;
    Controller_adaptor& operator=(Controller_adaptor&&) = delete;

    ~Controller_adaptor() = default;

    void registerAdaptor()
    {
        m_object.addVTable(
            sdbus::registerMethod("StartPairing")
                .withInputParamNames("time")
                .withOutputParamNames("resultCode")
                .implementedAs([this](const int32_t& time){ return this->StartPairing(time); }),
            sdbus::registerMethod("StopPairing")
                .withOutputParamNames("resultCode")
                .implementedAs([this](){ return this->StopPairing(); }),
            sdbus::registerSignal("PairingCountdown").withParameters<int32_t>("pairingCountdownSec"),
            sdbus::registerSignal("ControllerStateChanged").withParameters<bool>("state")
        ).forInterface(INTERFACE_NAME);
    }

public:
    void emitPairingCountdown(const int32_t& pairingCountdownSec)
    {
        m_object.emitSignal("PairingCountdown").onInterface(INTERFACE_NAME).withArguments(pairingCountdownSec);
    }

    void emitControllerStateChanged(const bool& state)
    {
        m_object.emitSignal("ControllerStateChanged").onInterface(INTERFACE_NAME).withArguments(state);
    }

private:
    virtual int32_t StartPairing(const int32_t& time) = 0;
    virtual int32_t StopPairing() = 0;

private:
    sdbus::IObject& m_object;
};

} // namespace com::jivi::DeviceManager
