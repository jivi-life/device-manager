#include "controller/ZigbeeController.h"
#include "adapter/MTResponse.h"

ZigbeeController::ZigbeeController(DBusSender& dbusSender) : dbusSender(dbusSender) {
    // Constructor implementation
    LOG("Creating Zigbee Controller");
    adapter = ZigbeeAdapter::getInstance();
}

ZigbeeController::~ZigbeeController() {
    LOG("Destroying Zigbee Controller");
    delete adapter;
}

void ZigbeeController::start() {
    // Start the Zigbee Controller
    LOG("Starting Zigbee Controller");
    try{
        if(adapter->start()) {
            MTResponse getDeviceInfoResponse = adapter->request(zstack::Subsystem::UTIL, "getDeviceInfo", {});
            if(getDeviceInfoResponse.isValid()) {
                // LOG("Device State: %d", getDeviceInfoResponse.getDataInt8("devicestate"));
                // LOG("Device Type: %d", getDeviceInfoResponse.getDataInt8("devicetype"));
                if(getDeviceInfoResponse.getDataInt8("devicestate") != (uint8_t)zstack::DeviceStates::ZB_COORD) {
                    LOG("Device is not a coordinator, starting startupFromApp");
                    adapter->request(zstack::Subsystem::ZDO, "startupFromApp", {100}, 60);
                }else{
                    LOG("Device is a coordinator, skipping startupFromApp");
                }
            }
        }else{
            LOG("Failed to start Zigbee Adapter");
        }
    }catch(const std::exception& e){
        LOG("Exception in Zigbee Controller start: %s", e.what());
    }
}

void ZigbeeController::StartPermitJoin() {
    MTResponse response = adapter->request(zstack::Subsystem::ZDO, "mgmtPermitJoinReq", {0x0F, 0xff, 0xfc, 30, 1});
    LOG("Permit Join Response: %d", response.getDataInt8("status"));
    // std::vector<uint8_t> response = adapter->request(zstack::Subsystem::SAPI, "permitJoiningRequest", {0xFF, 0xFC, 0x3C});
}