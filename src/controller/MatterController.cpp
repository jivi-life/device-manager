#include "controller/MatterController.h"

MatterController::MatterController(const std::map<std::string, std::string>& deviceIdNameMap
        , DeviceAddRemoveCallback addCallback
        , DeviceAddRemoveCallback removeCallback)
    : Controller(deviceIdNameMap, addCallback, removeCallback)
{
    CHIP_ERROR err = Initialize();
    if(err != CHIP_NO_ERROR) {
        ERROR("Failed to initialize MatterCommand: %s", chip::ErrorStr(err));
        return;
    };
}

MatterController::~MatterController() {
    ERROR("MatterController Destructor");
    Shutdown();
}

dbus::ResultCode MatterController::startPairing(const std::string& inSetupPayload) {
    TEST("MatterController startPairing %s", inSetupPayload.c_str());
    MatterPairing pairing;
    // TODO : NodeId 값 할당 로직 필요.
    CHIP_ERROR err = pairing.StartPairing(1, inSetupPayload);
    if (err != CHIP_NO_ERROR) {
        ERROR("Failed to start pairing: %s", chip::ErrorStr(err));
        return dbus::ResultCode::INVALID_REQUEST;
    }
    TEST("Pairing end");
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode MatterController::stopPairing() {
    TEST("MatterController stopPairing");
    return dbus::ResultCode::SUCCESS;
}

void MatterController::deviceAdded(const std::string& deviceId) {
    TEST("MatterController deviceAdded: %s", deviceId.c_str());
}

dbus::ResultCode MatterController::deviceRemoved(const std::string& deviceId) {
    TEST("MatterController deviceRemoved: %s", deviceId.c_str());
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode MatterController::ParseSetupPayload(const std::string& inSetupPayload) {
    chip::SetupPayload setupPayload;
    MatterSetupPayloadParser parser;
    CHIP_ERROR err = parser.ParseSetupPayload(inSetupPayload, setupPayload);
    if (err != CHIP_NO_ERROR) {
        ERROR("Failed to parse setup payload: %s", chip::ErrorStr(err));
        return dbus::ResultCode::INVALID_REQUEST;
    }
    parser.LogSetupPayload(setupPayload);

    return dbus::ResultCode::SUCCESS;
}

CHIP_ERROR MatterController::RunMatterCommand() {
    // NOT USE
    return CHIP_NO_ERROR;
}

chip::System::Clock::Timeout MatterController::GetWaitDuration() const {
    // NOT USE
    return chip::System::Clock::Seconds32(0);
}