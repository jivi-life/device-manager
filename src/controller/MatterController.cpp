#include "controller/MatterController.h"

MatterController::MatterController(const std::map<std::string, std::string>& deviceIdNameMap
        , DeviceAddRemoveCallback addCallback
        , DeviceAddRemoveCallback removeCallback)
    : Controller(deviceIdNameMap, addCallback, removeCallback)
{
    init();
}

MatterController::~MatterController() {

}

void MatterController::init() {
    TEST("MatterController init");
    // MatterStorage::GetInstance().SyncSetKeyValue("test", "test", 4);

    // example
    // CHIP_ERROR err = _exampleOperationalCredentialsIssuer.Initialize(MatterStorage::GetInstance());
    // if (err != CHIP_NO_ERROR) {
    //     ERROR("Failed to initialize ExampleOperationalCredentialsIssuer: %s", chip::ErrorStr(err));
    // }
}

dbus::ResultCode MatterController::startPermitJoin(const int32_t& time) {
    TEST("MatterController startPermitJoin");
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode MatterController::stopPermitJoin() {
    TEST("MatterController stopPermitJoin");
    return dbus::ResultCode::SUCCESS;
}

void MatterController::deviceAdded(const std::string& deviceId) {
    TEST("MatterController deviceAdded: %s", deviceId.c_str());
}

dbus::ResultCode MatterController::deviceRemoved(const std::string& deviceId) {
    TEST("MatterController deviceRemoved: %s", deviceId.c_str());
    return dbus::ResultCode::SUCCESS;
}