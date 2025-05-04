#include "controller/MatterController.h"

MatterController::MatterController()
{
    // MatterCommand 초기화
    CHIP_ERROR err = Initialize();
    if(err != CHIP_NO_ERROR) {
        ERROR("Failed to initialize MatterCommand: %s", chip::ErrorStr(err));
        return;
    };
}

MatterController::~MatterController() {
    LOG("Destroying MatterController");
    Execute();
}

void MatterController::HandleTask(const dbus::ControllerTask& task) {
    switch(task.type) {
        case dbus::ControllerTaskType::PairDevice:
            StartPairing(std::get<dbus::PairDeviceInput>(task.data).setupPayload);
            break;
        case dbus::ControllerTaskType::PairDeviceStop:
            StopPairing();
            break;
        case dbus::ControllerTaskType::RemoveDevice:
            RemoveDevice(std::get<dbus::RemoveDeviceInput>(task.data).deviceId, std::get<dbus::RemoveDeviceInput>(task.data).forceRemove, std::get<dbus::RemoveDeviceInput>(task.data).block);
            break;
        case dbus::ControllerTaskType::SetDevice:
            SetDevice(std::get<dbus::SetDeviceInput>(task.data).deviceId, std::get<dbus::SetDeviceInput>(task.data).setCommandJson);
            break;
    }
}

dbus::ResultCode MatterController::StartPairing(const std::string& inSetupPayload) {
    TEST("MatterController startPairing %s", inSetupPayload.c_str());
    MatterPairing pairing(PairingMode::Code);
    // TODO : NodeId 값 할당 로직 필요.
    CHIP_ERROR err = pairing.StartPairing(1, inSetupPayload);
    if (err != CHIP_NO_ERROR) {
        ERROR("Failed to start pairing: %s", chip::ErrorStr(err));
        return dbus::ResultCode::INVALID_REQUEST;
    }
    TEST("Pairing end");
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode MatterController::StopPairing() {
    TEST("MatterController stopPairing");
    return dbus::ResultCode::SUCCESS;
}

void MatterController::DeviceAdded(const std::string& deviceId) {
    TEST("MatterController deviceAdded: %s", deviceId.c_str());
}

dbus::ResultCode MatterController::DeviceRemoved(const std::string& deviceId) {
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
    // Shutdown 진행
    Shutdown();
    return CHIP_NO_ERROR;
}

chip::System::Clock::Timeout MatterController::GetWaitDuration() const {
    return chip::System::Clock::Seconds32(10);
}

void MatterController::SetDevice(const std::string& deviceId, const std::string& setCommandJson) {
    // TODO
    TEST("setDevice: %s", deviceId.c_str());
}

void MatterController::RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    // TODO
    TEST("removeDevice: %s", deviceId.c_str());
}