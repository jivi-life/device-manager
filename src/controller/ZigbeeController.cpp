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
            // TODO [backup]: 채널을 설정한다면 설정한 채널과 세팅된 채널을 비교하는 로직 추가.
            // TODO [GreenPower] : green power 'deviceJoined' 이벤트 처리 추가.
            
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
                // TODO [검토] : "disconnected" callback은 herdsman의 emit 'close' 에서 사용되는데 검토 후 구현.
                onAdapterDisconnected(response);
            });
            adapter->setCallback("deviceLeave", [&](const MTResponse& response){
                onDeviceLeave(response);
            });
            // adapter의 callback 등록 : SerialPort에서 adapter의 메서드를 호출하는 callback.
            adapter->registerDataHandler();

            // TODO #23 : herdsman controller.ts 170 line 참고해서 구현 필요.

            // coordinator 디바이스 생성.
            Device* coordinator = deviceController.getCoordinator();
            if(coordinator == nullptr){
                LOG("No coordinator in database.");
                uint64_t coordinatorIEEE = adapter->getCoordinatorIEEE();
                if(coordinatorIEEE == 0) ERROR("Failed to get coordinator IEEE address."); // 불가능한 상황인것같은데 일단 ERROR 로그 처리.
                // zigbee 네트워크에서 코디네이터의 network address는 0임.
                coordinator = deviceController.addDevice(controller::DeviceType::COORDINATOR, coordinatorIEEE, 0, true);
                coordinator->requestActiveEndpoints();

                for(const uint8_t& endpointId : coordinator->getEndpointIds()){
                    coordinator->getEndpoint(endpointId)->updateSimpleDescriptor();
                }
                
                // TODO #23 : 백업에 쓰는건가?
                // coordinator.save();
            }

            // TODO #23 : herdsman controller.ts 215 line 참고해서 구현 필요.
            deviceController.backupDeviceAndEndpoints();
            deviceController.loadDeviceAndEndpoints();
            LOG("Zigbee Controller start success");
        }else{
            ERROR("Failed to start Zigbee Adapter");
        }
    }catch(const std::exception& e){
        ERROR("Exception in Zigbee Controller start: %s", e.what());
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
// FOR TEST
void ZigbeeController::TestRequestZcl(const int32_t& deviceNwkAddr, const int32_t& endpointId, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) {
    
    Device* testDevice = deviceController.getDevice(static_cast<uint16_t>(deviceNwkAddr));
    if(testDevice == nullptr){
        LOG("Device not found. %d", deviceNwkAddr);
        return;
    }else{
        testDevice->TestRequestZcl(static_cast<uint8_t>(endpointId), clusterName, commandName, payload);
    }   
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
    if(!deviceController.hasDevice(IEEEAddr)){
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
    // TODO [batteryDevice-sendQueue] : battery를 사용하는 Device의 경우 sleep 상태에 들어가면 요청을 처리하지 못하기 때문에 응답이 가능한 경우가 되었을때 implicitCheckin을 통해 처리하지 못한 요청이 쌓여있는 queue를 다 처리한다.
    /* 구현 내용 설명
    * 배터리로 동작하는 디바이스의 경우 슬립모드가 가능하고 슬립모드일때는 zigbee network의 데이터를 수신하지 못한다.
    * */
    // joinedDevice->implicitCheckin();

    if(joinedDevice->getInterviewCompleted() == false){
        joinedDevice->startInterview();
    }
}

void ZigbeeController::onZclPayload(const MTResponse& response) {
    if(response.isValid() == false){
        LOG("Invalid ZCL Payload");
        return;
    }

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

    // TODO : "incomingMsgExt"의 IEEEADDR 경우에 대한 처리 필요. 현재 "incomingMsgExt"로 들어오면 에러 발생하는 상황.
    uint16_t deviceNwkAddr = response.getDataUint16("srcaddr");
    uint16_t clusterId = response.getDataUint16("clusterid");
        
    Device* device = nullptr;
    if(clusterId == zcl::cluster::CLUSTERS.at("touchlink").ID){
        // This is handled by touchlink // TODO : touchlink 관련 로직 찾아서 구현.
        return;
    }else if (clusterId == zcl::cluster::CLUSTERS.at("greenPower").ID){
        // TODO [GreenPower] : 아래 herdsman 코드 참고해서 구현.(greenPower)
        // try {
        //     // Custom clusters are not supported for Green Power since we need to parse the frame to get the device.
        //     frame = Zcl.Frame.fromBuffer(payload.clusterID, payload.header, payload.data, {});
        // } catch (error) {
        //     logger.debug(`Failed to parse frame green power frame, ignoring it: ${error}`, NS);
        //     return;
        // }

        // await this.greenPower.onZclGreenPowerData(payload, frame);

        // // lookup encapsulated gpDevice for further processing
        // device = Device.byNetworkAddress(frame.payload.srcID & 0xffff);
    }else{
        if(response.getCommand() == "incomingMsg") device = deviceController.getDevice(deviceNwkAddr);
        /**
         * 재전송된 Xiaomi 메시지의 처리.
         * 일부 Xiaomi 라우터 Device는 Xiaomi EndDevice 메시지를 재전송합니다.
         * 이러한 메시지의 네트워크 주소는 Xiaomi 라우터의 주소로 설정됩니다.
         * 따라서 실제로는 메시지가 EndDevice에서 왔지만 Xiaomi 라우터에서 왔다고 판단됩니다.
         * 이러한 메시지를 처리하면 잘못된 상태 업데이트가 발생합니다.
         * EndDevice의 네트워크 주소는 이러한 메시지의 groupId 값 입니다.
         */

        // if (device?.manufacturerName === 'LUMI' && device?.type == 'Router' && payload.groupID) {
        //     logger.debug(`Handling re-transmitted Xiaomi message ${device.networkAddress} -> ${payload.groupID}`, NS);
        //     device = Device.byNetworkAddress(payload.groupID);
        // }

        // try {
        //     frame = Zcl.Frame.fromBuffer(payload.clusterID, payload.header, payload.data, device ? device.customClusters : {});
        // } catch (error) {
        //     logger.debug(`Failed to parse frame: ${error}`, NS);
        // }

    }

    if(device == nullptr){
        if(response.getCommand() == "incomingMsg"){
            device = identifyUnknownDevice(deviceNwkAddr);
        }
        if(device == nullptr){
            LOG("Device not found. %d", deviceNwkAddr);
            return; 
        }
    }

    LOG("received Payload : deviceNwkAddr=%d, clusterId=%d", deviceNwkAddr, clusterId);
    device->updateLastSeen();
    device->setLinkQuality(response.getDataUint8("linkquality"));
    device->onZclData(response);

}

void ZigbeeController::onZdoResponse(const MTResponse& response) {
    LOG("ZDO response: %s", utils::hexString(response.getData()).c_str());
    if(response.getCommand() == "nwkAddrRsp"
    || response.getCommand() == "ieeeAddrRsp"){
        if(response.getDataUint8("status") == zstack::zdo::Status::SUCCESS){
            deviceController.updateDeviceNetworkAddress(response.getDataIEEEAddr("ieeeaddr"), response.getDataUint16("nwkaddr"));
        }
    }else if(response.getCommand() == "concentratorIndCb"){
        // 일부 라우터들은 단축 주소가 변경될 수 있으며 이 변경 알림이 코디네이터에서 누락될 수 있습니다.
        // 이는 정전이나 기타 서비스 중단이 있을 때 발생할 수 있습니다.
        // 추가 알림을 보내지 않아 장치가 오프라인 상태가 될 수 있습니다.
        // 하지만 이러한 장치들은 대신 단축 주소와 긴 주소를 모두 포함하는 Concentrator Indicator Callback 명령을 보낼 수 있어 우리가 매핑을 업데이트할 수 있게 합니다.
        deviceController.updateDeviceNetworkAddress(response.getDataIEEEAddr("extaddr"), response.getDataUint16("srcaddr"));
    }else if(response.getCommand() == "endDeviceAnnceInd"){
        // device.implicitCheckin(); // TODO [batteryDevice-sendQueue]
        deviceController.updateDeviceNetworkAddress(response.getDataIEEEAddr("ieeeaddr"), response.getDataUint16("nwkaddr"));
    }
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
    // TODO [backup] : block된 디바이스인지 판단하는 로직 추가. blocked device list 를 파일로 저장해두었다가 불러와야 함. 그래서 backup으로 분류.
    return false;
}

Device* ZigbeeController::identifyUnknownDevice(const uint16_t& nwkAddr) {
    if(unknownDevices.find(nwkAddr) != unknownDevices.end()){
        // prevent duplicate triggering
        return nullptr;
    }

    LOG("Trying to identify unknown device with address '0x%04X'", nwkAddr);
    unknownDevices.insert(nwkAddr);
    try{
        MTResponse addrReqResponse = adapter->requestZDO("ieeeAddrReq", DataBuilder().add(nwkAddr).add(0).add(0).build());
        // ieeeAddrReq는 ieeeAddrRsp 응답을 받는다.
        // {"status", ParameterType::UINT8},
        // {"ieeeaddr", ParameterType::IEEEADDR},
        // {"nwkaddr", ParameterType::UINT16},
        // {"startindex", ParameterType::UINT8},
        // {"numassocdev", ParameterType::UINT8},
        // {"assocdevlist", ParameterType::BUFFER},

        if(addrReqResponse.getDataInt8("status") == zstack::zdo::Status::SUCCESS){
            uint64_t ieeeAddr = addrReqResponse.getDataIEEEAddr("ieeeaddr");
            Device* device = deviceController.getDevice(ieeeAddr);
            if(device != nullptr){
                device->setNetworkAddress(nwkAddr);
                unknownDevices.erase(nwkAddr);
            }
            return device;
        }else{
            throw std::runtime_error("ieeeAddrRsp error: " + std::to_string(addrReqResponse.getDataInt8("status")));
        }
    }catch(const std::exception& e){
        WARN("Failed to identify unknown device with address '0x%04X': %s", nwkAddr, e.what());
        return nullptr;
    }
}