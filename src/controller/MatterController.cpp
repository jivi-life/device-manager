#include "controller/MatterController.h"

MatterController::MatterController(GDBusConnection* connection)
    : BaseController(connection, MATTER_CONTROLLER_DBUS_PATH)
{
    LOG("MatterController initialized.");
    // TODO: Matter SDK 초기화 구현
}

MatterController::~MatterController() {
    LOG("Destroying MatterController");
    // TODO: Matter SDK 정리 구현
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
            RemoveDevice(std::get<dbus::RemoveDeviceInput>(task.data).deviceId, 
                        std::get<dbus::RemoveDeviceInput>(task.data).forceRemove, 
                        std::get<dbus::RemoveDeviceInput>(task.data).block);
            break;
        case dbus::ControllerTaskType::SetDevice:
            SetDevice(std::get<dbus::SetDeviceInput>(task.data).deviceId, 
                     std::get<dbus::SetDeviceInput>(task.data).setCommandJson);
            break;
        default:
            WARN("MatterController: Unhandled task type");
            break;
    }
}

dbus::ResultCode MatterController::OnStartPairing(int32_t time) {
    // Matter pairing은 setupPayload가 필요하므로 이 메서드는 사용하지 않음
    // 대신 StartPairing(setupPayload)를 사용
    LOG("MatterController OnStartPairing: time parameter not used for Matter");
    return dbus::ResultCode::NOT_IMPLEMENTED;
}

dbus::ResultCode MatterController::OnStopPairing() {
    return StopPairing();
}

dbus::ResultCode MatterController::StartPairing(const std::string& setupPayload) {
    LOG("MatterController StartPairing: %s", setupPayload.c_str());
    // TODO: Matter pairing 구현
    return dbus::ResultCode::NOT_IMPLEMENTED;
}

dbus::ResultCode MatterController::StopPairing() {
    LOG("MatterController StopPairing");
    // TODO: Matter pairing 중지 구현
    return dbus::ResultCode::NOT_IMPLEMENTED;
}

void MatterController::SetDevice(const std::string& deviceId, const std::string& setCommandJson) {
    LOG("MatterController SetDevice: %s", deviceId.c_str());
    // TODO: Device 제어 구현
}

void MatterController::RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    LOG("MatterController RemoveDevice: %s, force: %d, block: %d", deviceId.c_str(), forceRemove, block);
    // TODO: Device 제거 구현
}
