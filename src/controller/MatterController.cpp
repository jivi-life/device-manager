#include "controller/MatterController.h"

MatterController::MatterController(sdbus::IConnection& connection)
    : ControllerBase(connection, MATTER_CONTROLLER_DBUS_PATH)
{
    LOG("MatterController initialized.");
    // TODO: Matter SDK 초기화 구현
}

MatterController::~MatterController() {
    LOG("Destroying MatterController");
    // TODO: Matter SDK 정리 구현
}

core::ResultCode MatterController::OnStartPairing(int32_t time) {
    // Matter pairing은 setupPayload가 필요하므로 이 메서드는 사용하지 않음
    // 대신 StartPairing(setupPayload)를 사용
    LOG("MatterController OnStartPairing: time parameter not used for Matter");
    return core::ResultCode::NOT_IMPLEMENTED;
}

core::ResultCode MatterController::OnStopPairing() {
    return StopMatterPairing();
}

core::ResultCode MatterController::StartPairing(const std::string& setupPayload) {
    LOG("MatterController StartPairing: %s", setupPayload.c_str());
    // TODO: Matter pairing 구현
    return core::ResultCode::NOT_IMPLEMENTED;
}

core::ResultCode MatterController::StopMatterPairing() {
    LOG("MatterController StopPairing");
    // TODO: Matter pairing 중지 구현
    return core::ResultCode::NOT_IMPLEMENTED;
}

core::ResultCode MatterController::RemoveDevice(const std::string& deviceId, const bool& forceRemove, const bool& block) {
    LOG("MatterController RemoveDevice: %s, force: %d, block: %d", deviceId.c_str(), forceRemove, block);
    // TODO: Device 제거 구현
    return core::ResultCode::NOT_IMPLEMENTED;
}
