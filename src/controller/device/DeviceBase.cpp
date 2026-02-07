#include "controller/device/DeviceBase.h"
#include "shared_core/util/log.h"
#include "controller/database/DeviceDAO.h"
#include "controller/ControllerBase.h"

DeviceBase::DeviceBase(sdbus::IConnection& connection, const std::string& deviceId)
    : AdaptorInterfaces(connection, sdbus::ObjectPath{std::string(DEVICE_DBUS_PATH_PREFIX) + deviceId})
    , _deviceId(deviceId)
    , _protocolType("")
    , _deviceName(deviceId)
    , _dbusObjectPath(std::string(DEVICE_DBUS_PATH_PREFIX) + deviceId) {
    registerAdaptor();
    LOG("Device DBus interface exported at %s", _dbusObjectPath.c_str());
}

DeviceBase::~DeviceBase() {
    unregisterAdaptor();
}

std::string DeviceBase::GetInfo() {
    LOG("[DBus] GetInfo called for device: %s", _deviceId.c_str());
    Json::Value deviceInfoJson = GetDeviceInfoJson();
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    writer["emitUTF8"] = true;
    return Json::writeString(writer, deviceInfoJson);
}

std::map<std::string, std::string> DeviceBase::GetEndpointIdPathList() {
    LOG("[DBus] GetEndpointIdPathList called for device: %s", _deviceId.c_str());
    return GetEndpointIdPathMap();
}

int32_t DeviceBase::SetName(const std::string& deviceName) {
    LOG("[DBus] SetName called for device: %s, name: %s", _deviceId.c_str(), deviceName.c_str());
    return static_cast<int32_t>(SetDeviceName(deviceName));
}

std::tuple<std::string, int32_t> DeviceBase::GetName() {
    LOG("[DBus] GetName called for device: %s", _deviceId.c_str());
    std::string deviceName;
    dbus::ResultCode result = GetDeviceName(deviceName);
    return {deviceName, static_cast<int32_t>(result)};
}

dbus::ResultCode DeviceBase::SetDeviceName(const std::string& deviceName) {
    if (_deviceName != deviceName) {
        _deviceName = deviceName;
        DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(_deviceId, deviceName);
        // DeviceManager의 _deviceIdNameMap도 동기화
        ControllerBase::UpdateDeviceName(_deviceId, deviceName);
        EmitNameChanged(deviceName);
        LOG("Device name updated: %s -> %s", _deviceId.c_str(), deviceName.c_str());
    }
    return dbus::ResultCode::SUCCESS;
}

dbus::ResultCode DeviceBase::GetDeviceName(std::string& deviceName) const {
    deviceName = _deviceName;
    return dbus::ResultCode::SUCCESS;
}

void DeviceBase::EmitNameChanged(const std::string& deviceName) {
    emitNameChanged(deviceName);
}
