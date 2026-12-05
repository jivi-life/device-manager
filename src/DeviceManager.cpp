#include "DeviceManager.h"

#include "insight/InsightManager.h"

// MCP tool 정의/등록(DeviceManager::RegisterTools)은 DeviceManagerTools.cpp로 분리되어 있다.

DeviceManager::DeviceManager()
{
    LOG("DeviceManager initialized.");
    ControllerBase::SetDeviceIdNameMap(&_deviceIdNameMap);
    ControllerBase::SetCallback(
        [this](const std::string& id) { OnDeviceAdded(id); },
        [this](const std::string& id) { OnDeviceRemoved(id); });

    _zigbeeController = std::make_unique<ZigbeeController>();
    _matterController = std::make_unique<MatterController>();

    // Insight 워커가 분석 완료 후 deviceId로 살아있는 device를 안전하게 조회하도록 연결.
    InsightManager::GetInstance().SetDeviceResolver(
        [this](const std::string& id) -> std::shared_ptr<DeviceBase> {
            return _zigbeeController->GetDeviceShared(id);
        });

    // 컨트롤러 준비 후 DB 스냅샷으로 기기 목록 복원(z2m 미연결 시에도 목록 제공).
    RestoreBackup();

    RegisterTools();
}

void DeviceManager::RestoreBackup()
{
    // 전체 스냅샷으로 in-memory device 객체 복원. z2m 연결 시 update 경로로 런타임 값이 채워진다.
    auto snapshots = DeviceDAO::GetInstance().ReadAllDeviceSnapshots();
    for (const auto& snap : snapshots) {
        if (snap.protocolType.empty() || snap.protocolType == "Zigbee") {
            if (_zigbeeController) _zigbeeController->RestoreDevice(snap);
        }
    }
    _deviceIdNameMap = DeviceDAO::GetInstance().ReadAllDevicesIdName();
}

void DeviceManager::OnDeviceAdded(const std::string& deviceId)
{
    _deviceIdNameMap[deviceId] = deviceId;
    DeviceDAO::GetInstance().InsertOrUpdateDeviceIdName(deviceId, deviceId);
    // 최초 등록 시점은 인터뷰 진행 중. 이후 상태 전이는 DeviceBase::SetRegistrationState가 송신한다.
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("DeviceAdded",
            {{"deviceId", deviceId}, {"registrationState", device::regstate::INTERVIEWING}});
}

void DeviceManager::OnDeviceRemoved(const std::string& deviceId)
{
    _deviceIdNameMap.erase(deviceId);
    DeviceDAO::GetInstance().DeleteDevice(deviceId);
    if (ControllerBase::GetBroadcaster())
        ControllerBase::GetBroadcaster()->Publish("DeviceRemoved", {{"deviceId", deviceId}});
}

DeviceBase* DeviceManager::GetDeviceByIdOrName(const std::string& deviceIdOrName)
{
    std::string deviceId;
    for (const auto& [devId, devName] : _deviceIdNameMap) {
        if (devId == deviceIdOrName) { deviceId = devId; break; }
        if (devName == deviceIdOrName) deviceId = devId;
    }
    if (deviceId.empty()) return nullptr;

    DeviceBase* device = _zigbeeController->GetDevice(deviceId);
    return device;
}

std::vector<jivi::model::Device> DeviceManager::GetAllDevices(const std::string& locale)
{
    std::vector<jivi::model::Device> result;
    for (const auto& [id, device] : _zigbeeController->getDevicesMap()) {
        if (!device) continue;
        auto d = device->GetJiviModelDevice(locale);
        if (d.type == "Coordinator") continue;   // Coordinator(허브)는 목록에서 제외
        result.push_back(std::move(d));
    }
    return result;
}

core::Result<jivi::model::Device> DeviceManager::GetDevice(const std::string& deviceId, const std::string& locale)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device)
        return core::Err(core::NOT_FOUND,
            "No device matches id-or-name '" + deviceId +
            "'. Use a valid deviceId / friendly name from the provided device list.");
    auto d = device->GetJiviModelDevice(locale);
    if (d.type == "Coordinator")   // Coordinator(허브)는 노출하지 않는다
        return core::Err(core::NOT_FOUND,
            "No device matches id-or-name '" + deviceId +
            "'. Use a valid deviceId / friendly name from the provided device list.");
    return d;
}

core::ResultCode DeviceManager::SetDeviceName(const std::string& deviceId, const std::string& name)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    core::ResultCode rc = device->SetDeviceName(name);
    if (rc == core::SUCCESS) _deviceIdNameMap[deviceId] = name;
    return rc;
}

core::ResultCode DeviceManager::SetDeviceLocation(const std::string& deviceId, uint64_t locationId)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetLocation(locationId);
}

core::ResultCode DeviceManager::SetEndpointName(
    const std::string& deviceId, const std::string& endpointId, const std::string& name)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetEndpointName(endpointId, name);
}

core::ResultCode DeviceManager::SetEndpointLocation(
    const std::string& deviceId, const std::string& endpointId, uint64_t locationId)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetEndpointLocation(endpointId, locationId);
}

core::ResultCode DeviceManager::RemoveDevice(const std::string& deviceId, bool force, bool block)
{
    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;

    const std::string& proto = device->GetProtocolType();
    if (proto == "Zigbee") return _zigbeeController->RemoveDevice(deviceId, force, block);
    if (proto == "Matter") return _matterController->RemoveDevice(deviceId, force, block);
    return core::DEVICE_NOT_FOUND;
}

core::ResultCode DeviceManager::SetDeviceState(
    const std::string& deviceId,
    const nlohmann::json& state)
{
    ZigbeeDevice* device = _zigbeeController->GetDevice(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;
    return device->SetState(state);
}

std::vector<jivi::model::LocationInfo> DeviceManager::GetLocationList()
{
    return DeviceDAO::GetInstance().GetLocationList();
}

core::Result<uint64_t> DeviceManager::CreateLocation(const std::string& value)
{
    // DeviceDAO는 ObjectBox 예외를 던지는 어댑터다. 여기(경계)에서 잡아 Error로 변환해
    // 상위(라우트/LLM)로는 예외가 새지 않게 한다.
    try {
        auto [locationId, created] = DeviceDAO::GetInstance().CreateLocation(value);
        if (!created)
            return core::Err(core::ALREADY_EXISTS, "Location '" + value + "' already exists");
        return locationId;
    } catch (const std::exception& e) {
        ERROR("CreateLocation failed: %s", e.what());
        return core::Err(core::FAILED, std::string("CreateLocation failed: ") + e.what());
    }
}

core::ResultCode DeviceManager::UpdateLocation(uint64_t locationId, const std::string& value)
{
    return DeviceDAO::GetInstance().UpdateLocation(locationId, value);
}

core::ResultCode DeviceManager::DeleteLocation(uint64_t locationId)
{
    bool success = DeviceDAO::GetInstance().DeleteLocation(locationId);
    if (!success) return core::NOT_FOUND;

    for (const auto& [deviceId, _] : _deviceIdNameMap) {
        DeviceBase* device = GetDeviceByIdOrName(deviceId);
        if (device && device->GetLocationId() == locationId)
            device->ResetLocation();
    }
    return core::SUCCESS;
}

core::ResultCode DeviceManager::StartPairing(const std::string& protocol, int durationSec)
{
    if (protocol == "zigbee") return _zigbeeController->StartPairing(durationSec);
    if (protocol == "matter") return _matterController->StartPairing(durationSec);
    return core::INVALID_ARGUMENT;
}

core::ResultCode DeviceManager::StopPairing(const std::string& protocol)
{
    if (protocol == "zigbee") return _zigbeeController->StopPairing();
    if (protocol == "matter") return _matterController->StopPairing();
    return core::INVALID_ARGUMENT;
}

// ===== TEST-ONLY(registration-state): 제거 예정 =====
// registrationState를 강제로 설정하고, 중간상태면 분석을 재개한다(RestoreDevice와 동일 규칙).
// 테스트 전용. 운영 코드 아님.
core::ResultCode DeviceManager::SetRegistrationStateForTest(
    const std::string& deviceId, const std::string& registrationState)
{
    using namespace device::regstate;
    if (registrationState != INTERVIEWING && registrationState != INSIGHTING &&
        registrationState != READY && registrationState != DONE)
        return core::INVALID_ARGUMENT;

    DeviceBase* device = GetDeviceByIdOrName(deviceId);
    if (!device) return core::DEVICE_NOT_FOUND;

    const std::string id = device->GetDeviceId();
    device->ForceSetRegistrationStateForTest(registrationState);

    // insighting → 1차부터, ready → 2차만 재개. done/interviewing → 재개 없음.
    if (registrationState == INSIGHTING)
        InsightManager::GetInstance().RequestInsightServiceTrans(id);
    else if (registrationState == READY)
        InsightManager::GetInstance().RequestInsightServiceExposePrty(id);

    return core::SUCCESS;
}
// ===== /TEST-ONLY =====

nlohmann::json DeviceManager::GetToolList()
{
    return _tools.ListTools();
}

core::Result<nlohmann::json> DeviceManager::CallTool(const std::string& toolName, const nlohmann::json& args)
{
    return _tools.Call(toolName, args);
}
