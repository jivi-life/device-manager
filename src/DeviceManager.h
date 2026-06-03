#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <tuple>
#include <cstdint>
#include "jivi_core/common/result_code.h"
#include "jivi_core/common/util/log.h"
#include "jivi_core/service/devicemanager/DeviceManagerService.h"
#include "controller/ZigbeeController.h"
#include "controller/MatterController.h"
#include "database/DeviceDAO.h"

class DeviceManager : public jivi::service::dm::IDeviceManagerHandler {
public:
    DeviceManager();
    ~DeviceManager() override = default;

    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    // IDeviceManagerHandler 구현
    std::vector<jivi::model::Device> GetAllDevices() override;
    jivi::model::Device              GetDevice(const std::string& deviceId) override;

    core::ResultCode SetDeviceName    (const std::string& deviceId, const std::string& name) override;
    core::ResultCode SetDeviceLocation(const std::string& deviceId, uint64_t locationId) override;
    core::ResultCode RemoveDevice     (const std::string& deviceId, bool force, bool block) override;

    core::ResultCode SetEndpointState(
        const std::string& deviceId,
        const std::string& endpointId,
        const nlohmann::json& state) override;

    std::vector<jivi::model::LocationInfo> GetLocationList() override;
    std::pair<uint64_t, core::ResultCode>  CreateLocation(const std::string& value) override;
    core::ResultCode                        UpdateLocation(uint64_t locationId, const std::string& value) override;
    core::ResultCode                        DeleteLocation(uint64_t locationId) override;

    core::ResultCode StartPairing(const std::string& protocol, int durationSec) override;
    core::ResultCode StopPairing (const std::string& protocol) override;

    // IToolHandler
    nlohmann::json GetToolList() override;
    nlohmann::json CallTool(const std::string& toolName, const nlohmann::json& args) override;

    // DeviceManager 자체 메서드 (Controller 콜백에서 사용)
    void OnDeviceAdded  (const std::string& deviceId);
    void OnDeviceRemoved(const std::string& deviceId);

private:
    DeviceBase* GetDeviceByIdOrName(const std::string& deviceIdOrName);
    void RestoreBackup();

    std::unique_ptr<ZigbeeController> _zigbeeController;
    std::unique_ptr<MatterController> _matterController;
    std::map<std::string, std::string> _deviceIdNameMap;  // deviceId -> deviceName
};
