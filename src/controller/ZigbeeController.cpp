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
                // TODO : "disconnected" callback은 herdsman의 emit 'close' 에서 사용되는데 검토 후 구현.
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

bool ZigbeeController::removeDevice(const uint32_t& deviceId) {
    return deviceController.removeDevice(deviceId);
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
    LOG("Device joined start. networkAddr: 0x%04X, IEEEAddr: 0x%llx", networkAddr, IEEEAddr);
    
    if(isDeviceBlocked(IEEEAddr)){
        // block된 디바이스라면 디바이스 떠나게 하고 종료.
        MTResponse response = adapter->requestZDO("mgmtLeaveReq", DataBuilder().add(networkAddr).add(IEEEAddr).add(0x00).build());
        LOG("Device Blocked. mgmtLeaveReq Response: %d", response.getDataInt8("status"));
        return;
    }

    Device* joinedDevice;
    // 디바이스가 이미 존재하는지 확인 후 업데이트 혹은 생성.
    if(!deviceController.isDeviceExist(IEEEAddr)){
        LOG("New Device Joined. %llx", IEEEAddr);
        joinedDevice = deviceController.addDevice(controller::DeviceType::UNKNOWN, IEEEAddr, networkAddr, false);
    }else{
        LOG("Device Already Exists. %llx", IEEEAddr);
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
    // TODO
    /* incomingMsg
    {"groupid", ParameterType::UINT16},
    {"clusterid", ParameterType::UINT16},
    {"srcaddr", ParameterType::UINT16},
    {"srcendpoint", ParameterType::UINT8},
    {"dstendpoint", ParameterType::UINT8},
    {"wasbroadcast", ParameterType::UINT8},
    {"linkquality", ParameterType::UINT8},
    {"securityuse", ParameterType::UINT8},
    {"timestamp", ParameterType::UINT32},
    {"transseqnumber", ParameterType::UINT8},
    {"len", ParameterType::UINT8},
    {"data", ParameterType::BUFFER},
    */
    /* incomingMsgExt
    {"groupid", ParameterType::UINT16},
    {"clusterid", ParameterType::UINT16},
    * {"srcaddrmode", ParameterType::UINT8},
    * {"srcaddr", ParameterType::IEEEADDR}, 
    {"srcendpoint", ParameterType::UINT8},
    * {"srcpanid", ParameterType::UINT16},
    {"dstendpoint", ParameterType::UINT8},
    {"wasbroadcast", ParameterType::UINT8},
    {"linkquality", ParameterType::UINT8},
    {"securityuse", ParameterType::UINT8},
    {"timestamp", ParameterType::UINT32},
    {"transseqnumber", ParameterType::UINT8},
    * {"len", ParameterType::UINT16},
    {"data", ParameterType::BUFFER},
    */

    uint16_t groupId = response.getDataUint16("groupid");
    // TODO : "incomingMsgExt"의 IEEEADDR 경우에 대한 처리 필요. 현재 "incomingMsgExt"로 들어오면 에러 발생하는 상황.
    uint16_t deviceNwkAddr = response.getDataUint16("srcaddr");
    uint8_t endpoint = response.getDataUint8("srcendpoint");
    uint16_t clusterId = response.getDataUint16("clusterid");
    uint8_t linkQuality = response.getDataUint8("linkquality");
    uint8_t securityUse = response.getDataUint8("securityuse");
    uint32_t timestamp = response.getDataUint32("timestamp");
    LOG("onZclPayload : groupId=%d, clusterId=%d, deviceNwkAddr=%d, endpoint=%d, linkQuality=%d, securityUse=%d, timestamp=%d", groupId, clusterId, deviceNwkAddr, endpoint, linkQuality, securityUse, timestamp);
    
    ZCLFrameResponse zclFrameResponse(response.getDataBuffer("data"));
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
    // TODO : 디바이스를 삭제하는 요청인 "mgmtLeaveReq"->"mgmtLeaveRsp" 과의 연관성 파악 필요. 디바이스 삭제 요청에도 이 함수가 호출이 되는지?
    LOG("Device left: %s", utils::hexString(response.getData()).c_str());
    // {"srcaddr", ParameterType::UINT16},
    // {"extaddr", ParameterType::IEEEADDR},
    // {"request", ParameterType::UINT8},
    // {"removechildren", ParameterType::UINT8},
    // {"rejoin", ParameterType::UINT8},   
    uint16_t nwkAddr = response.getDataUint16("srcaddr");
    uint64_t ieeeAddr = response.getDataIEEEAddr("extaddr");
    uint8_t request = response.getDataInt8("request");
    uint8_t removechildren = response.getDataInt8("removechildren");
    uint8_t rejoin = response.getDataInt8("rejoin");
    deviceController.removeDevice(ieeeAddr);
}

bool ZigbeeController::isDeviceBlocked(const uint64_t& extaddr) const {
    // TODO : block된 디바이스인지 판단하는 로직 추가.
    return false;
}