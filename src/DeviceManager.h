#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <vector>
#include <string>
#include "dbus/DBusSignalEmitter.h"
#include "common/dbus/dbus_defs.h"
#include "common/util/log.h"
#include "util/json.h"
#include "controller/BaseController.h"
#include "controller/device/DeviceBase.h"
#include "controller/ZigbeeController.h"
#include "controller/MatterController.h"
#include "controller/device/ZigbeeDevice.h"
#include "controller/database/DeviceDAO.h"
#include <json/json.h>

class DeviceManager {
    /* DeviceManager는 모든 Device를 가장 상위단에서 관리하는 class.
     * - ZigbeeController, MatterController를 관리.
     * - DBus로 수신된 제어 명령을 전달.
     * - DeviceManager는 deviceName을 관리하고 Controller와 Device 객체들은 자신의 Name을 모른다.
     * - deviceName 데이터는 DB에 저장되고 초기화 시 복구된다.
     */
public:
    DeviceManager();
    ~DeviceManager();

    // 복사 및 할당 방지
    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    std::map<std::string, std::string> GetDeviceIdNameMap();
    json GetDeviceInfoJson(const std::string& deviceIdOrName);
    Json::Value GetDeviceStateJson(const std::string& deviceIdOrName);
    dbus::ResultCode RequestSetDevice(const std::string& deviceIdOrName, const std::string& requestJson);
    dbus::ResultCode RemoveDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block);
    dbus::ResultCode SetDeviceName(const std::string& deviceId, const std::string& deviceName);
    
    dbus::ResultCode StartZigbeePermitJoin(const int32_t& time);
    dbus::ResultCode StopZigbeePermitJoin();
    dbus::ResultCode StartMatterPairing(const std::string& setupPayload);
    dbus::ResultCode StopMatterPairing();
    

    // Controller에서 Device 추가/삭제시 호출되는 콜백 함수
    void DeviceAdded(const std::string& deviceId);
    void DeviceRemoved(const std::string& deviceId);
private:
    DBusSignalEmitter& _dbusSender = DBusSignalEmitter::GetInstance();
    ZigbeeController* _zigbeeController;
    MatterController* _matterController;
    std::map<std::string, std::string> _deviceIdNameMap;
    DeviceDAO _deviceDAO;

    Device* GetDevice(const std::string& deviceIdOrName);
    void RestoreBackup();
};
#endif // DEVICE_MANAGER_H