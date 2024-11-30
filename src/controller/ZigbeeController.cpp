#include "controller/ZigbeeController.h"
#include "adapter/MTResponse.h"

ZigbeeController::ZigbeeController(DBusSender& dbusSender) : dbusSender(dbusSender) {
    // Constructor implementation
    LOG("Creating Zigbee Controller");
    adapter = new ZigbeeAdapter();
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

        }else{
            LOG("Failed to start Zigbee Adapter");
        }
    }catch(const std::exception& e){
        LOG("Exception in Zigbee Controller start: %s", e.what());
    }
}

void ZigbeeController::StartPermitJoin() {
    // MTResponse response = adapter->request(zstack::Subsystem::ZDO, "mgmtPermitJoinReq", {0x0F, 0xff, 0xfc, 30, 1});
    // LOG("Permit Join Response: %d", response.getDataInt8("status"));
    // std::vector<uint8_t> response = adapter->request(zstack::Subsystem::SAPI, "permitJoiningRequest", {0xFF, 0xFC, 0x3C});
}

void ZigbeeController::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    adapter->TestRequest(static_cast<zstack::Subsystem>(subsystem), command, request);
}
