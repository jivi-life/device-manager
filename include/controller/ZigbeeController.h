#ifndef ZIGBEE_CONTROLLER_H
#define ZIGBEE_CONTROLLER_H

#include "adapter/ZigbeeAdapter.h"
#include "dbus/DBusSender.h"
#include "adapter/MTResponse.h"
#include "util/DataBuilder.h"
#include "controller/DeviceController.h"
#include "controller/device/Device.h"
#include "controller/types.h"
#include "controller/device/ZCLFrameResponse.h"
#include <unordered_set>
#include "util/json.h"
class ZigbeeController {
public:
    ZigbeeController(DBusSender& dbusSender, DeviceController& deviceController);
    ~ZigbeeController();
    void start();
    void StartPermitJoin();
    void TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request);
    void TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload);

private:
    ZigbeeAdapter* adapter;
    DBusSender& dbusSender;
    DeviceController& deviceController;

    std::unordered_set<uint16_t> unknownDevices;

    void onDeviceJoined(const MTResponse& response);
    void onZclPayload(const MTResponse& response);
    void onZdoResponse(const MTResponse& response);
    void onAdapterDisconnected(const MTResponse& response);
    void onDeviceLeave(const MTResponse& response);

    bool isDeviceBlocked(const uint64_t& extaddr) const;
    Device* identifyUnknownDevice(const uint16_t& nwkAddr);
};

#endif // ZIGBEE_CONTROLLER_H