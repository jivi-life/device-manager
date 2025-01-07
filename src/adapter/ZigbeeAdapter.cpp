#include "adapter/ZigbeeAdapter.h"

uint8_t ZigbeeAdapter::transId = 0;
std::mutex ZigbeeAdapter::transIdMutex;

ZigbeeAdapter::ZigbeeAdapter() {
    // Constructor implementation
    serialPort = new SerialPort("/dev/ttyACM0");
    znp = new ZigbeeNetworkProcessor(serialPort);
    nvAdapter = new ZigbeeAdapterNV(znp);
}

ZigbeeAdapter::~ZigbeeAdapter() {
    LOG("Destroying Zigbee Adapter");
    delete serialPort;
    delete znp;
    delete nvAdapter;
}

bool ZigbeeAdapter::start() {
    LOG("Starting Zigbee Adapter");
    if(znp->init() == false) {
        ERROR("Failed to init Zigbee Network Processor");
        return false;
    }

    // Send ping
    try{
        MTResponse responsePing = znp->requestRetryWithReply(zstack::Subsystem::SYS, "ping", {});
    }catch(const std::exception& e){
        ERROR("Error sending ping: %s", e.what());
        return false;
    }
    
    try{
        // version
        LOG("Request version");
        MTResponse responseVer = znp->requestWithReply(zstack::Subsystem::SYS,"version",{});
        if(responseVer.isValid()) {
            LOG("transportrev: %d", responseVer.getDataUint8("transportrev"));
            LOG("product: %d", responseVer.getDataUint8("product"));
            LOG("majorrel: %d", responseVer.getDataUint8("majorrel"));
            LOG("minorrel: %d", responseVer.getDataUint8("minorrel"));
            LOG("maintrel: %d", responseVer.getDataUint8("maintrel"));
            LOG("revision: %d", responseVer.getDataUint32("revision"));
        }

        nvAdapter->init();

        if(nvAdapter->checkConfigured()){
            // BeingStartUp : 이전에 config 되어 있음.
            beginStartup();
        }else{
            LOG("Not BeingStartUp"); // 처음 시작이거나 backup 적용이 필요??
            // TODO [backup] : 처음 시작 인지 Restore 시작(backup 불러오기) 인지 판단 로직 추가.
            StartCommissioning();
        }
    }catch(const std::exception& e){
        ERROR("Failed to start Zigbee Adapter: %s", e.what());
        return false;
    }

    /* register 코디네이터 endpoints */
    registerEndpoints();
    
    /* add green power group */
    addToGroup(242, 0x0b84);
    return true;
}

// FOR TEST
void ZigbeeAdapter::TestRequest(const int32_t& subsystem, const std::string& command, const std::vector<int32_t>& request) {
    znp->requestNoReply(static_cast<zstack::Subsystem>(subsystem), command, std::vector<uint8_t>(request.begin(), request.end()));
}

void ZigbeeAdapter::StartCommissioning() {
    /* clear and reset the adapter */
    nvAdapter->deleteNV(zstack::nv::ItemId::NIB);
    ClearAdapter();
    
    /* commission the network as per parameters */
    nvAdapter->updateCommissioningNV();
    LOG("beginning network commissioning");
    /* configure channel */
    // nv 메모리에 channellist write 해서 굳이 안해도 됨.
    // await this.znp.request(Subsystem.APP_CNF, 'bdbSetChannel', {isPrimary: 0x1, channel: Utils.packChannelList(nwkOptions.channelList)});
    // await this.znp.request(Subsystem.APP_CNF, 'bdbSetChannel', {isPrimary: 0x0, channel: 0x0});

    std::future<MTResponse> futureRes = znp->beginSyncRead(zstack::Subsystem::ZDO, "stateChangeInd", 60);
    znp->requestWithReply(zstack::Subsystem::APP_CNF, "bdbStartCommissioning", {0x04});
    try {
         MTResponse response = futureRes.get();
         if(response.isValid() && response.getDataInt8("state") == 0x09){
            // "stateChangeInd"-"state" 값이 2번 0x08, 0x09가 수신 됩니다. 둘 중 하나라도 0x09가 수신 되면 성공으로 판단.
            // 0x08: ZigBee 코디네이터로 시작 중
            // 0x09: ZigBee 코디네이터로 시작 완료
            LOG("network commissioning success");
         }else{
            throw std::runtime_error("network commissioning failed");
         }
    } catch (const std::exception& e) {
        throw std::runtime_error("network commissioning timed out - most likely network with the same panId or extendedPanId already exists nearby");
    }

    /* wait for NIB to settle (takes different amount of time of different platforms */
    LOG("waiting for NIB to settle");
    uint8_t retryCnt = 0;
    while(retryCnt < 10){
        std::this_thread::sleep_for(std::chrono::seconds(3));
        MTResponseNV responseNIB = nvAdapter->readNV(zstack::nv::ItemId::NIB);
        if(responseNIB.isNIBValid()){
            LOG("NIB settled");
            break;
        }
        retryCnt++;
        if(retryCnt == 10){
            throw std::runtime_error("network commissioning failed - timed out waiting for nib to settle");
        }
    }

    /* validate provisioned PAN ID */
    MTResponse responseNwkInfo = znp->requestWithReply(zstack::Subsystem::ZDO, "extNwkInfo", {});
    if(responseNwkInfo.isValid()){
        // TODO [backup] : 설정된 panid(아래의 panid)와 설정했던 panid(backup 파일의 panid 또는 새로 설정한 panid) 체크 로직 추가
        LOG("panid: %d", responseNwkInfo.getDataUint16("panid"));
        LOG("extendedpanid: %d", responseNwkInfo.getDataIEEEAddr("extendedpanid"));
        LOG("channel: %d", responseNwkInfo.getDataUint8("channel"));
    }

    LOG("network commissioned");
    /* write configuration flag */
    nvAdapter->writeConfigurationFlag();
}

void ZigbeeAdapter::ClearAdapter() {
    LOG("Clearing adapter using startup option 3");
    nvAdapter->writeNV(zstack::nv::ItemId::STARTUP_OPTION, {0x03});
    ResetAdapter();
    nvAdapter->writeNV(zstack::nv::ItemId::STARTUP_OPTION, {0x00});
}

void ZigbeeAdapter::ResetAdapter() {
    LOG("adapter reset requested");
    znp->requestWithReply(zstack::Subsystem::SYS, "resetReq", {static_cast<uint8_t>(zstack::ResetType::SOFT)});
    LOG("adapter reset successful");
}

uint64_t ZigbeeAdapter::getCoordinatorIEEE() {
    MTResponse responseIEEE = znp->requestWithReply(zstack::Subsystem::UTIL, "getDeviceInfo", {});
    if(responseIEEE.isValid()){
        return responseIEEE.getDataIEEEAddr("ieeeaddr");
    }
    return 0;
}

void ZigbeeAdapter::beginStartup() {
    LOG("beginStartup");
    MTResponse responseDeviceInfo = znp->requestWithReply(zstack::Subsystem::UTIL, "getDeviceInfo", {});
    if(responseDeviceInfo.isValid()){
        LOG("deviceInfo: %d", responseDeviceInfo.getDataUint8("devicestate"));
        if(responseDeviceInfo.getDataUint8("devicestate") != zstack::DeviceStates::ZB_COORD){
            LOG("starting adapter as coordinator");
            std::future<MTResponse> futureRes = znp->beginSyncRead(zstack::Subsystem::ZDO, "stateChangeInd", 60);
            uint16_t startDelay = 100;
            znp->requestNoReply(zstack::Subsystem::ZDO, "startupFromApp", DataBuilder().add(startDelay).build());
            MTResponse responseStartup = futureRes.get();
            if(responseStartup.isValid() && responseStartup.getDataInt8("state") == 0x09){
                LOG("adapter successfully started in coordinator mode.");
            }else{
                throw std::runtime_error("Failed to stateChangeInd");
            }
        }else{
            LOG("adapter is already running in coordinator mode");
        }
    }else{
        throw std::runtime_error("Failed to getDeviceInfo");
    }
}

void ZigbeeAdapter::registerEndpoints() {
    MTResponse response = requestZDO("activeEpReq",{0,0,0,0});
    // "activeEpReq" 는 "activeEpRsp" 응답을 받는다.
    if(response.isValid()){
        std::vector<uint8_t> activeEndpoints = response.getDataListUint8("activeeplist");
        for(const std::vector<uint8_t>& endpoint : zstack::COORD_REGISTER_ENDPOINTS){
            bool found = false;
            for(const uint8_t& activeEp : activeEndpoints){
                if(activeEp == endpoint[0]){
                    found = true;
                    break;
                }
            }
            if(!found){
                MTResponse responseReg = znp->requestWithReply(zstack::Subsystem::AF, "register", endpoint);
                if(responseReg.isValid() == false || responseReg.getDataUint8("status") != zstack::ZnpCommandStatus::SUCCESS){
                    WARN("register endpoint failed: %d, endpoint data: %s", responseReg.getDataUint8("status"), utils::hexString(endpoint).c_str());
                }
            }
        }
    }
}

void ZigbeeAdapter::addToGroup(const uint8_t& endpoint, const uint16_t& groupId) { 
    MTResponse response = znp->requestWithReply(zstack::Subsystem::ZDO, "extFindGroup", DataBuilder().add(endpoint).add(groupId).build());
    if(response.isValid() && response.getDataUint8("status") == 1){
        MTResponse responseAdd = znp->requestWithReply(zstack::Subsystem::ZDO, "extAddGroup", DataBuilder().add(endpoint).add(groupId).add(0).build());
        if(responseAdd.isValid() == false || responseAdd.getDataUint8("status") != 0x00){
            ERROR("extAddGroup failed: %d, endpoint: %d, groupId: %d", responseAdd.getDataUint8("status"), endpoint, groupId);
        }
    }
}

void ZigbeeAdapter::receivedDataHandler(const MTResponse& response) {
    // 데이터 유효성 검사
    if(callbackMap.empty()){
        LOG("No callback registered");
        return;
    }else if(!response.isValid()){
        LOG("Invalid response");
        return;
    }else if(response.getType() != zstack::Type::AREQ){
        LOG("Invalid response type: %d", response.getType());
        return;
    }

    if(response.getSubsystem() == zstack::Subsystem::ZDO){
        callbackMap["zdoResponse"](response);

        if(response.getCommand() == "tcDeviceInd"){
            callbackMap["deviceJoined"](response);
        }else if(response.getCommand() == "endDeviceAnnceInd"){
            // TODO: EndDevice인 경우 최적의 라우팅 경로를 탐색하는 "extRouteDisc"을 호출. 근데 debounce를 왜 쓰는지 파악 필요.
            // /* istanbul ignore else */
            // if (Zdo.Buffalo.checkStatus<Zdo.ClusterId.END_DEVICE_ANNOUNCE>(object.payload.zdo)) {
            //     const zdoPayload = object.payload.zdo[1];
            //     // Only discover routes to end devices, if bit 1 of capabilities === 0 it's an end device.
            //     const isEndDevice = zdoPayload.capabilities.deviceType === 0;

            //     if (isEndDevice) {
            //         if (!this.deviceAnnounceRouteDiscoveryDebouncers.has(zdoPayload.nwkAddress)) {
            //             // If a device announces multiple times in a very short time, it makes no sense
            //             // to rediscover the route every time.
            //             const debouncer = debounce(
            //                 () => {
            //                     // eslint-disable-next-line @typescript-eslint/no-floating-promises
            //                     this.queue.execute<void>(async () => {
            //                         /* istanbul ignore next */
            //                         this.discoverRoute(zdoPayload.nwkAddress, false).catch(() => {});
            //                     }, zdoPayload.nwkAddress);
            //                 },
            //                 60 * 1000,
            //                 {immediate: true},
            //             );
            //             this.deviceAnnounceRouteDiscoveryDebouncers.set(zdoPayload.nwkAddress, debouncer);
            //         }

            //         const debouncer = this.deviceAnnounceRouteDiscoveryDebouncers.get(zdoPayload.nwkAddress);
            //         assert(debouncer);
            //         debouncer();
            //     }
            // }
        }else if(response.getCommand() == "leaveInd"){
            if(response.getDataUint8("rejoin") == 0){
                callbackMap["deviceLeave"](response);
            }
        }
    }else if(response.getSubsystem() == zstack::Subsystem::AF){
        if(response.getCommand() == "incomingMsg" || response.getCommand() == "incomingMsgExt"){
            callbackMap["zclPayload"](response);
        }
    }
}

void ZigbeeAdapter::setCallback(std::string command, CallbackType callback) {
    if (callbackMap.find(command) == callbackMap.end()) {
        callbackMap[command] = callback;
    }else{
        LOG("Callback for command already exists: %s", command.c_str());
    }
}

MTResponse ZigbeeAdapter::requestZDO(std::string command, const std::vector<uint8_t>& data) {
    // ZDO Callback 존재 확인하고 있으면 ZDO callback의 데이터를 return.
    if(zstack::ZDO_CALLBACK.find(command) != zstack::ZDO_CALLBACK.end()) {
        std::string callbackCommand = zstack::ZDO_CALLBACK.at(command);
        // ZDO Callback 응답 대기
        std::future<MTResponse> futureRes = znp->beginSyncRead(zstack::Subsystem::ZDO, callbackCommand);
        // 실제 요청 reqeust 송신
        MTResponse response = znp->requestWithReply(zstack::Subsystem::ZDO, command, data);
        // 실제 요청의 응답 확인.
        if(response.isValid() && response.getDataInt8("status") == zstack::zdo::Status::SUCCESS){
            return futureRes.get();
        }else{
            LOG("Failed to request ZDO command : %s", command.c_str());
            return MTResponse(mtresponse::ErrorCode::REQUEST_FAILED);
        }
    }else{
        // Callback 없으면 requestWithReply 호출.
        return znp->requestWithReply(zstack::Subsystem::ZDO, command, data);
    }
}

MTResponse ZigbeeAdapter::sendZclFrameToEndpoint(uint16_t deviceNwkAddr, uint8_t destEndpoint, uint8_t srcEndpoint, uint16_t clusterId, const ZCLFrame& zclFrameData, uint8_t retryCount) {
    // zcl request 는 두 가지 응답을 받을 수 있음. 1) dataConfirm 2) incomingMsg
    // 1) dataConfirm: dataRequest가 성공했는지 응답을 받아 확인함. (always)
    // 2) incomingMsg: Response가 있으면 요청에 대한 결과 데이터를 이 응답으로 받음. (Response가 있는 경우)
    //    incomingMsg 의 'data' 필드를 ZCLFrameResponse로 변환하여 사용.
    
    // checkInterpanLock(); // TODO [PollCtrl] : 왜 필요한지 분석 필요.(herdsman 참고)

    uint8_t transId = getNextTransId();
    std::vector<uint8_t> requestData = DataBuilder().add(deviceNwkAddr).add(destEndpoint).add(srcEndpoint==0?1:srcEndpoint).add(clusterId).add(transId).add(0).add(30).add(zclFrameData.getFrameLength()).add(zclFrameData.getFrameData()).build();

    /* 1. dataConfirm 응답 대기 생성. */
    std::future<MTResponse> futureResDataConfirm = znp->beginSyncRead(zstack::Subsystem::AF, "dataConfirm", 10);
    /* 2. incomingMsg 응답 대기 생성. */
    std::future<MTResponse> futureResIncomingMsg; // response 있는 경우 사용.
    zcl::ZclRequestResponseMap zclResMap {
        .address = deviceNwkAddr,
        .endpoint = destEndpoint,
        .clusterId = clusterId,
        .frameType = zclFrameData.getFrameType(),
        .direction = zcl::frame::Direction::SERVER_TO_CLIENT,
        .transactionSequenceNumber = zclFrameData.getZclFrameTransactionId(),
        .commandIdentifier = zclFrameData.getResponseCommandId(),
    };
    if(zclFrameData.hasResponse() && zclFrameData.getDisableDefaultResponse() == true){
        futureResIncomingMsg = znp->beginSyncReadZcl(zclResMap);
    }
    /* 3. dataRequest 요청. */
    MTResponse reqResponse = znp->requestWithReply(zstack::Subsystem::AF, "dataRequest", requestData);
    /* 4. dataRequest 의 response 확인. */
    if(reqResponse.isValid() && reqResponse.getDataInt8("status") == zstack::ZnpCommandStatus::SUCCESS){
        /* 5. dataConfirm 응답 확인. */
        MTResponse dataConfirmResponse = futureResDataConfirm.get();
        
        if(dataConfirmResponse.isValid() == false){
            /* 5-1. dataConfirm 응답이 invalid 한 경우 */
            ERROR("dataConfirmResponse is invalid. retry: %d", retryCount+1);
            if(retryCount > 3){
                return dataConfirmResponse;
            }else{
                return sendZclFrameToEndpoint(deviceNwkAddr, destEndpoint, srcEndpoint, clusterId, zclFrameData, retryCount + 1);
            }
        }else if(zstack::ZnpCommandStatus dataConfirmError = static_cast<zstack::ZnpCommandStatus>(dataConfirmResponse.getDataInt8("status")); 
                dataConfirmError != zstack::ZnpCommandStatus::SUCCESS){
            /* 5-2. dataConfirm 응답 오류 = dataRequest 가 실패함. */
            WARN("dataConfirm error. device=%d, endpoint=%d, clusterId=%d, error=%d", deviceNwkAddr, destEndpoint, clusterId, dataConfirmError);
            if(futureResIncomingMsg.valid()) znp->cancelSyncReadZcl(zclResMap);

            const std::set<zstack::ZnpCommandStatus> recoverableErrors = {
                zstack::ZnpCommandStatus::NWK_NO_ROUTE,
                zstack::ZnpCommandStatus::MAC_NO_ACK,
                zstack::ZnpCommandStatus::MAC_CHANNEL_ACCESS_FAILURE,
                zstack::ZnpCommandStatus::MAC_TRANSACTION_EXPIRED,
                zstack::ZnpCommandStatus::BUFFER_FULL,
                zstack::ZnpCommandStatus::MAC_NO_RESOURCES,
            };

            if(recoverableErrors.contains(dataConfirmError) == false && retryCount > 3){
                /* 5-2-1. dataConfirm 응답 오류. retry 안함 */
                ERROR("Unrecoverable error or retry count exceeded(%d). device=%d, endpoint=%d, clusterId=%d, error=%d", retryCount, deviceNwkAddr, destEndpoint, clusterId, dataConfirmError);
                return MTResponse();
            }else{
                /* 5-2-2. dataConfirm 응답 오류. retry 함 */
                if (dataConfirmError == zstack::ZnpCommandStatus::MAC_CHANNEL_ACCESS_FAILURE
                    || dataConfirmError == zstack::ZnpCommandStatus::BUFFER_FULL
                    || dataConfirmError == zstack::ZnpCommandStatus::MAC_NO_RESOURCES
                ) {
                    /**
                     * MAC_CHANNEL_ACCESS_FAILURE: 여러 명령이 동시에 실행되면 MAC 채널 액세스 실패 오류가 발생할 수 있습니다. 이는 네트워크에 너무 많은 트래픽이 있기 때문입니다.
                     * 일정 시간의 쿨링 기간 후에 이 명령을 한 번 재시도하세요.
                     * BUFFER_FULL: 여러 명령이 동시에 실행되면 버퍼가 가득 차게 됩니다. 일정 시간을 기다린 후 재시도하세요.
                     * MAC_NO_RESOURCES: 메모리 리소스가 없어서 작업이 완료되지 않았습니다. 일정 시간을 기다린 후 재시도하세요.
                     */
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    return sendZclFrameToEndpoint(deviceNwkAddr, destEndpoint, srcEndpoint, clusterId, zclFrameData, retryCount + 1);
                }else{
                    // TODO : herdsman 코드에서 assocGetWithAddress, assocRemove 같은 동작을 하는데 검토 후 구현 필요.
                    return sendZclFrameToEndpoint(deviceNwkAddr, destEndpoint, srcEndpoint, clusterId, zclFrameData, retryCount + 1);
                }
            }
        }
        /* 6. incomingMsg 응답 return. */
        if(futureResIncomingMsg.valid()){
            return futureResIncomingMsg.get();
        }else{
            return dataConfirmResponse;
        }
    }else{
        LOG("Failed to request. device=%d, endpoint=%d, clusterId=%d, zclFrame=%s", deviceNwkAddr, destEndpoint, clusterId, utils::hexString(zclFrameData.getFrameData()).c_str());
        return reqResponse;
    }
}

void ZigbeeAdapter::registerDataHandler() {
    // SerialPort에서 adapter의 메서드를 호출하는 callback.
    serialPort->setAdapterCallback([&](const MTResponse& response){
        receivedDataHandler(response);
    });
}

