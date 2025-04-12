#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <vector>
#include <string>
#include "dbus/DBusSender.h"
#include "dbus/dbus_defs.h"
#include "util/log.h"
#include "util/json.h"
#include "controller/ControllerBase.h"
#include "controller/device/DeviceBase.h"
#include "controller/ZigbeeController.h"
#include "controller/MatterController.h"
#include "controller/device/ZigbeeDevice.h"
#include "controller/database/DeviceDAO.h"
class DeviceManager {
    /* DeviceManager는 모든 Device를 가장 상위단에서 관리하는 class.
     * - ZigbeeController, MatterController를 통해 각각의 Device에 DBus로 수신된 제어 명령을 전달한다.
     * - DeviceManager는 deviceName을 관리하고 Controller와 Device 객체들은 자신의 Name을 모른다.
     * - deviceName 데이터는 DB에 저장되고 초기화 시 복구된다.
     */
public:
    DeviceManager();
    ~DeviceManager();

    // 복사 및 할당 방지
    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    void init();

    std::map<std::string, std::string> getDeviceIdNameMap();
    json getDeviceInfoJson(const std::string& deviceIdOrName);
    dbus::ResultCode requestSetDevice(const std::string& deviceIdOrName, const std::string& requestJson);
    dbus::ResultCode removeDevice(const std::string& deviceIdOrName, const bool& forceRemove, const bool& block);
    dbus::ResultCode setDeviceName(const std::string& deviceId, const std::string& deviceName);
    
    dbus::ResultCode startZigbeePermitJoin(const int32_t& time);
    dbus::ResultCode stopZigbeePermitJoin();
    dbus::ResultCode startMatterPairing(const std::string& setupPayload);
    dbus::ResultCode stopMatterPairing();
    

    // Controller에서 Device 추가/삭제시 호출되는 콜백 함수
    void deviceAdded(const std::string& deviceId);
    void deviceRemoved(const std::string& deviceId);
private:
    DBusSender& _dbusSender = DBusSender::getInstance();
    ZigbeeController* _zigbeeController;
    MatterController* _matterController;
    std::map<std::string, std::string> _deviceIdNameMap;
    DeviceDAO _deviceDAO;

    Device* getDevice(const std::string& deviceIdOrName);
    void restoreBackup();
};
#endif // DEVICE_MANAGER_H