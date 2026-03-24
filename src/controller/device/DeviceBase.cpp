#include "controller/device/DeviceBase.h"
#include "jivi_core/common/util/log.h"
#include "controller/database/DeviceDAO.h"
#include "controller/ControllerBase.h"

namespace {

std::string normalizeLocale(const std::string& locale) {
    return locale.empty() ? "en_US" : locale;
}

}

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

dm_client::DeviceInfo DeviceBase::GetInfo(const std::string& locale) {
    const std::string resolvedLocale = normalizeLocale(locale);
    LOG("[DBus] GetInfo called for device: %s, locale: %s", _deviceId.c_str(), resolvedLocale.c_str());

    dm_client::DeviceInfo info = GetDeviceInfoStruct();
    auto localizedInfo = DeviceDAO::GetInstance().GetDeviceLocaleInfo(_deviceId, resolvedLocale);
    if (localizedInfo.has_value()) {
        if (!localizedInfo->type.empty()) {
            info.type = localizedInfo->type;
        }
        if (!localizedInfo->description.empty()) {
            info.description = localizedInfo->description;
        }
        if (!localizedInfo->vendor.empty()) {
            info.vendor = localizedInfo->vendor;
        }
        if (!localizedInfo->powerSource.empty()) {
            info.powerSource = localizedInfo->powerSource;
        }
    }

    return info;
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
    core::ResultCode result = GetDeviceName(deviceName);
    return {deviceName, static_cast<int32_t>(result)};
}

core::ResultCode DeviceBase::SetDeviceName(const std::string& deviceName) {
    if (_deviceName != deviceName) {
        _deviceName = deviceName;
        DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(_deviceId, deviceName);
        ControllerBase::UpdateDeviceName(_deviceId, deviceName);
        EmitNameChanged(deviceName);
        LOG("Device name updated: %s -> %s", _deviceId.c_str(), deviceName.c_str());
    }
    return core::ResultCode::SUCCESS;
}

core::ResultCode DeviceBase::GetDeviceName(std::string& deviceName) const {
    deviceName = _deviceName;
    return core::ResultCode::SUCCESS;
}

void DeviceBase::EmitNameChanged(const std::string& deviceName) {
    emitNameChanged(deviceName);
}

void DeviceBase::SetOnline(bool online) {
    if (_online == online) {
        return;
    }

    _online = online;
    LOG("Device online state updated: %s -> %s", _deviceId.c_str(), _online ? "online" : "offline");
}

std::tuple<uint64_t, int32_t> DeviceBase::GetLocation() {
    LOG("[DBus] GetLocation called for device: %s", _deviceId.c_str());
    return {_locationId, static_cast<int32_t>(core::ResultCode::SUCCESS)};
}

void DeviceBase::ResetLocation() {
    SetLocation(0);
}

int32_t DeviceBase::SetLocation(const uint64_t& locationId) {
    LOG("[DBus] SetLocation called for device: %s, locationId: %llu", _deviceId.c_str(), static_cast<unsigned long long>(locationId));
    if (locationId != 0) {
        auto value = DeviceDAO::GetInstance().GetLocationById(locationId);
        if (!value.has_value()) {
            return static_cast<int32_t>(core::ResultCode::NOT_FOUND);
        }
    }
    if (_locationId != locationId) {
        _locationId = locationId;
        DeviceDAO::GetInstance().SetDeviceLocationId(_deviceId, locationId);
        emitLocationChanged(locationId);
        LOG("Device location updated: %s -> locationId %llu", _deviceId.c_str(), static_cast<unsigned long long>(locationId));
    }
    return static_cast<int32_t>(core::ResultCode::SUCCESS);
}
