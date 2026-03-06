#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <tuple>
#include <cstdint>
#include <sdbus-c++/sdbus-c++.h>
#include "shared_core/dbus/devicemanager/server/DeviceManager-glue.h"
#include "shared_core/common/result_code.h"
#include "shared_core/common/util/log.h"
#include <json/json.h>
#include "controller/ControllerBase.h"
#include "controller/device/DeviceBase.h"
#include "controller/ZigbeeController.h"
#include "controller/MatterController.h"
#include "controller/database/DeviceDAO.h"

#define DEVICE_MANAGER_DBUS_PATH "/com/jivi/DeviceManager"

/**
 * DeviceManager는 모든 Device를 가장 상위단에서 관리하는 class.
 * - ZigbeeController, MatterController를 관리.
 * - DBus(sdbus-c++)로 수신된 제어 명령을 전달.
 * - deviceName 데이터는 DB에 저장되고 초기화 시 복구된다.
 *
 * sdbus::AdaptorInterfaces를 사용하여 IObject 생성 및 adaptor 초기화를
 * 자동으로 처리함 (sdbus-c++ 권장 패턴).
 */
class DeviceManager : public sdbus::AdaptorInterfaces<com::jivi::DeviceManager_adaptor> {
public:
    DeviceManager(sdbus::IConnection& connection);
    ~DeviceManager();

    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    std::map<std::string, std::string> GetDeviceIdPathMap();
    core::ResultCode RemoveDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block);
    core::ResultCode SetDeviceName(const std::string& deviceId, const std::string& deviceName);

    void DeviceAdded(const std::string& deviceId);
    void DeviceRemoved(const std::string& deviceId);

    void EmitDeviceAdded(const std::string& deviceId, const std::string& devicePath);
    void EmitDeviceRemoved(const std::string& deviceId, const std::string& devicePath);

private:
    // DBus adaptor 가상 함수 구현 (com.jivi.DeviceManager)
    std::map<std::string, std::string> GetDeviceIdPathList() override;
    int32_t RequestDeviceRemove(const std::string& deviceId, const bool& forceRemove, const bool& block) override;
    int32_t RequestSetDeviceName(const std::string& deviceId, const std::string& deviceName) override;
    std::vector<sdbus::Struct<uint64_t, std::string>> GetLocationList() override;
    std::tuple<uint64_t, int32_t> CreateLocation(const std::string& value) override;
    int32_t UpdateLocation(const uint64_t& locationId, const std::string& value) override;
    int32_t DeleteLocation(const uint64_t& locationId) override;

    sdbus::IConnection* _connection;
    std::unique_ptr<ZigbeeController> _zigbeeController;
    std::unique_ptr<MatterController> _matterController;
    std::map<std::string, std::string> _deviceIdNameMap;  // deviceId -> deviceName

    DeviceBase* GetDevice(const std::string& deviceIdOrName);  // deviceId 또는 deviceName으로 검색
    void RestoreBackup();  // deviceId, deviceName 데이터를 DB에서 읽어와 복구
    std::string GetDeviceDbusPath(const std::string& deviceId);
};
