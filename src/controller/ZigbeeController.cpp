#include "controller/ZigbeeController.h"

ZigbeeController::ZigbeeController(DBusSender& dbusSender, DeviceController& deviceController) : dbusSender(dbusSender), deviceController(deviceController) {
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
            // TODO : (1) 채널을 설정한다면 설정한 채널과 세팅된 채널을 비교하는 로직 추가.
            // TODO : (2) adapter를 다른 클래스에서 사용 할 수 있도록 inject 하는 코드 추가.
            // TODO : (3) green power 'deviceJoined' 이벤트 처리 추가.
            
            // adapter start 완료 후 adapter 사용 가능.
            deviceController.setAdapter(adapter);
            
            LOG("Registering callbacks");
            // callback 등록 : adapter에서 ZigbeeController의 메서드를 호출 할 수 있도록 등록.
            adapter->setCallback("deviceJoined", [&](const MTResponse& response){
                onDeviceJoined(response);
            });
            adapter->setCallback("zclPayload", [&](const MTResponse& response){
                onZclPayload(response);
            });
            adapter->setCallback("zdoResponse", [&](const MTResponse& response){
                onZdoResponse(response);
            });
            adapter->setCallback("disconnected", [&](const MTResponse& response){
                onAdapterDisconnected(response);
            });
            adapter->setCallback("deviceLeave", [&](const MTResponse& response){
                onDeviceLeave(response);
            });
            // adapter의 callback 등록 : SerialPort에서 adapter의 메서드를 호출하는 callback.
            adapter->registerDataHandler();
            LOG("Zigbee Controller start success");
        }else{
            LOG("Failed to start Zigbee Adapter");
        }
    }catch(const std::exception& e){
        LOG("Exception in Zigbee Controller start: %s", e.what());
    }
}

void ZigbeeController::StartPermitJoin() {
    MTResponse response = adapter->requestZDO("mgmtPermitJoinReq", DataBuilder().add(0x0F).add(0xfffc).add(30).add(1).build());
    LOG("Permit Join Response: %d", response.getDataInt8("status"));
}

// FOR TEST
void ZigbeeController::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    adapter->TestRequest(static_cast<zstack::Subsystem>(subsystem), command, request);
}

void ZigbeeController::onDeviceJoined(const MTResponse& response) {
    // DeviceJoined 는 "tcDeviceInd"로 발생하는 이벤트.
    // tcDeviceInd data : {"nwkaddr", ParameterType::UINT16},{"extaddr", ParameterType::IEEEADDR},{"parentaddr", ParameterType::UINT16},
    uint16_t networkAddr = response.getDataUint16("nwkaddr");
    uint64_t IEEEAddr = response.getDataIEEEAddr("extaddr");
    // uint16_t parentaddr = response.getDataUint16("parentaddr");
    LOG("Device joined start. networkAddr: 0x%04X, IEEEAddr: 0x%16X", networkAddr, IEEEAddr);
    
    if(isDeviceBlocked(IEEEAddr)){
        // block된 디바이스라면 디바이스 떠나게 하고 종료.
        MTResponse response = adapter->requestZDO("mgmtLeaveReq", DataBuilder().add(networkAddr).add(IEEEAddr).add(0x00).build());
        LOG("Device Blocked. mgmtLeaveReq Response: %d", response.getDataInt8("status"));
        return;
    }

    Device* joinedDevice;
    // 디바이스가 이미 존재하는지 확인 후 업데이트 혹은 생성.
    if(!deviceController.isDeviceExist(IEEEAddr)){
        LOG("New Device Joined. %d", IEEEAddr);
        joinedDevice = deviceController.addDevice(device::DeviceType::UNKNOWN, IEEEAddr, networkAddr, false);
    }else{
        LOG("Device Already Exists. %d", IEEEAddr);
        joinedDevice = deviceController.getDevice(IEEEAddr);
        if(joinedDevice->getNetworkAddress() != networkAddr){
            LOG("Network Address Changed. %d -> %d", joinedDevice->getNetworkAddress(), networkAddr);
            joinedDevice->setNetworkAddress(networkAddr);
        }
    }
    
    joinedDevice->updateLastSeen();
    // TODO : joinedDevice의 모든 Endpoint에 처리중인 요청이 있으면 강제 완료하는 코드 추가. (endpoint-zcl request 의 queue를 사용하는 방식을 활용할 듯?)
    // joinedDevice->implicitCheckin();

    if(joinedDevice->getInterviewCompleted() == false){
        joinedDevice->startInterview();
    }
}

void ZigbeeController::onZclPayload(const MTResponse& response) {
    LOG("ZCL payload: %s", utils::hexString(response.getData()).c_str());
    // TODO
}

void ZigbeeController::onZdoResponse(const MTResponse& response) {
    LOG("ZDO response: %s", utils::hexString(response.getData()).c_str());
    // TODO : 아래 herdsman 코드 참고해서 구현.
    // switch (clusterId) {
    //     case Zdo.ClusterId.NETWORK_ADDRESS_RESPONSE: {
    //         /* istanbul ignore else */
    //         if (Zdo.Buffalo.checkStatus<typeof clusterId>(response)) {
    //             this.onNetworkAddress(response[1]);
    //         }
    //         break;
    //     }

    //     case Zdo.ClusterId.IEEE_ADDRESS_RESPONSE: {
    //         /* istanbul ignore else */
    //         if (Zdo.Buffalo.checkStatus<typeof clusterId>(response)) {
    //             this.onIEEEAddress(response[1]);
    //         }
    //         break;
    //     }

    //     case Zdo.ClusterId.END_DEVICE_ANNOUNCE: {
    //         /* istanbul ignore else */
    //         if (Zdo.Buffalo.checkStatus<typeof clusterId>(response)) {
    //             this.onDeviceAnnounce(response[1]);
    //         }
    //         break;
    //     }
    // }
}

void ZigbeeController::onAdapterDisconnected(const MTResponse& response) {    
    LOG("Adapter disconnected: %s", utils::hexString(response.getData()).c_str());
    // TODO
}

void ZigbeeController::onDeviceLeave(const MTResponse& response) {
    LOG("Device left: %s", utils::hexString(response.getData()).c_str());
    // TODO
}

bool ZigbeeController::isDeviceBlocked(const uint64_t& extaddr) const {
    // TODO : block된 디바이스인지 판단하는 로직 추가.
    return false;
}