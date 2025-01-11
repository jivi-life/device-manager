#include "controller/device/Device.h"

Device::Device(controller::DeviceType type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted) {
    this->type = type;
    this->ieeeAddr = ieeeAddr;
    this->networkAddress = networkAddress;
    this->interviewCompleted = interviewCompleted;
}

Device::~Device() {
    // TODO [backup] : device 백업 데이터 저장을 여기서?
}

// Setters
void Device::setAdapter(ZigbeeAdapter* adapter) {
    this->adapter = adapter;
}

void Device::setCoordinator(Device* coordinatorDevice) {
    this->coordinator = coordinatorDevice;
}

void Device::setNetworkAddress(const uint16_t& networkAddress) {
    if(this->networkAddress != networkAddress){
        LOG("Device %llx network address changed from %d to %d", ieeeAddr, this->networkAddress, networkAddress);
        this->networkAddress = networkAddress;
    }
}

void Device::setLinkQuality(const uint8_t& linkQuality) {
    this->linkQuality = linkQuality;
}

void Device::updateLastSeen() {
    this->lastSeen = utils::getCurrentTimestamp();
}

// Getters

uint64_t Device::getIEEEAddress() const {
    return ieeeAddr;
}

uint16_t Device::getNetworkAddress() const {
    return networkAddress;
}

controller::DeviceType Device::getType() const {
    return type;
}

bool Device::getInterviewCompleted() const {
    return interviewCompleted;
}

// 장치 인터뷰 진행.
void Device::startInterview() {
    if(interviewing) {
        WARN("Interview already in progress for %llx", ieeeAddr);
        return;
    }

    std::exception_ptr err;
    interviewing = true;
    LOG("Interview - start device %llx", ieeeAddr);
    try {
        interviewInternal();
        LOG("Interview - completed for device %llx", ieeeAddr);
        interviewCompleted = true;
    } catch (const std::exception& e) {
        LOG("Interview - failed for device %llx with error %s", ieeeAddr, e.what());
        err = std::current_exception();
    }
    interviewing = false;

    // TODO [exception] : 상위 코드에서 예외 처리 필요.
    // if(err) {
    //     std::rethrow_exception(err);
    // }
}

void Device::interviewInternal() {
    /** 1) Node Descriptor **/
    LOG("Interview - request node descriptor for device %llx", ieeeAddr);
    if(manufacturerID.has_value() == false || type == controller::DeviceType::UNKNOWN) {
        if(requestNodeDescriptor() == false) {
            ERROR("Interview failed because cannot get Node Descriptor for device %llx", ieeeAddr);
            return;
        }
    }
    
    if(manufacturerID == 4619 && type == controller::DeviceType::ENDDEVICE) {
        // Tuya 엔드 디바이스가 페어링할 시간을 줍니다. 그렇지 않으면 즉시 연결이 끊어집니다.
        LOG("Interview - Detected Tuya end device, waiting 10 seconds...");
        sleep(10);
    }
    /** 2) End point. **/
    LOG("Interview - request active endpoints for device %llx", ieeeAddr);
    // Xiaomi, Aqara, Opple 장치는 첫 번째 active endpoints 요청에 응답하지 않으므로 2번 시도합니다.
    bool isRequestActiveEndpointsSuccess = false;
    for(int i = 0; i < 2; i++) {
        try{
            requestActiveEndpoints();
            isRequestActiveEndpointsSuccess = true;
            break;
        }catch(const std::exception& e) {
            WARN("Interview - Failed to request active endpoints for device %llx, error: %s", ieeeAddr, e.what());
        }
    }
    if(!isRequestActiveEndpointsSuccess) {
        ERROR("Interview - Failed can not get active endpoints %llx", ieeeAddr);
        return;
    }
    LOG("Interview - adding active endpoints for device %llx, next step: update endpoints info", ieeeAddr);

    for(std::unique_ptr<EndPoint>& ep : endpoints) {
        ep->updateSimpleDescriptor();
        if(ep->isSupportInputCluster("genBasic")) {
            LOG("Interview - read genBasic attributes. %llx, endpoint %d", ieeeAddr, ep->getEndpointID());
            ep->readGenBasic();
            updateDeviceData(*ep);
        }

        // Enroll IAS device : 보안 및 안전 관련 장치를 지원하기 위해 설계된 클러스터
        if(ep->isSupportInputCluster("ssIasZone")) {
            LOG("Interview - enroll IAS device. %llx, endpoint %d", ieeeAddr, ep->getEndpointID());
            // TODO [IasZone] : herdsman code 의 enrollIASDevice 참고해서 구현 필요.
        }
    }
    // Bind poll control : 에너지 효율적인 네트워크 동작을 지원하기 위해 설계된 클러스터, 폴링 간격 등을 설정하는 클러스터
    for(std::unique_ptr<EndPoint>& ep : endpoints) {
        if(ep->isSupportInputCluster("genPollCtrl")) {
            LOG("Interview - bind poll control. %llx, endpoint %d", ieeeAddr, ep->getEndpointID());
            try{
                ZCLFrameResponse chkinResponse = ep->readAttribute("genPollCtrl", "checkinInterval");
                checkinInterval = utils::toUint32(chkinResponse.getParsedPayload_global()[0].at("checkinInterval")) / 4; // 250ms 단위로 표현되어 있음.
            }catch(const std::exception& e){
                checkinInterval = -1;
            }
            
            ep->bindEndPoint("genPollCtrl", coordinator->getNetworkAddress(), 1); // coordinator의 endpoint 1번과 바인딩.
        }
    }

    for(std::unique_ptr<EndPoint>& ep : endpoints) {
        // Device의 database가 없으니 모든 Attribute 를 read 해서 읽어온다.
        // 불필요한 read 요청이 발생하지만 interview 시점에만 하니까 문제 없을 것 같다.
        // TODO [검토] : 모든 attribute를 읽는 것이 맞을까... herdsman db 를 가져오게되면 필요없을것같고, 만약 db에 없는 디바이스라면 그때 실행하거나 해당 클러스터의 필수세팅에 대해서만 가져오도록 하는것이 좋을듯 하다.
        // ep->readAllAttributes();
    }
}

// 장치 노드 디스크립터 요청.
// 장치 제조사, 타입 정보를 읽어온다.
bool Device::requestNodeDescriptor() {
    MTResponse response = adapter->requestZDO("nodeDescReq", DataBuilder().add(networkAddress).add(networkAddress).build());
    // "nodeDescReq" 요청은 "nodeDescRsp" 응답을 받는다.
    
    if(response.getDataUint8("status") == 0){
        manufacturerID = response.getDataUint16("manufacturercode");
        uint8_t l_c_u_data = response.getDataUint8("logicaltype_cmplxdescavai_userdescavai");
        uint8_t logicalType = l_c_u_data & 0x07; // 하위 3비트(0~2) 추출
        switch (logicalType) {
            case 0:
                type = controller::DeviceType::COORDINATOR;
                break;
            case 1:
                type = controller::DeviceType::ROUTER;
                break;
            case 2:
                type = controller::DeviceType::ENDDEVICE;
                break;
        }
    }

    if(this->manufacturerID.has_value() && this->type != controller::DeviceType::UNKNOWN) return true;
    return false;
}

void Device::requestActiveEndpoints() {
    // "activeEpReq" 는 "activeEpRsp" 응답을 받는다.
    MTResponse response = adapter->requestZDO("activeEpReq", DataBuilder().add(networkAddress).add(networkAddress).build());
    if(response.isValid() && response.getDataUint8("status") == 0){
        std::vector<uint8_t> activeEndpoints = response.getDataListUint8("activeeplist");
        for(uint8_t epID : activeEndpoints){
            // 0번 엔드포인트는 ZCL에 의하면 유효하지 않으므로 무시.
            if (epID != 0) {
                createEndpoint(epID);
            }
        }
        // 사라진 엔드포인트를 제거합니다. (예를 들어 사용자 정의 장치의 경우).
        auto it = endpoints.begin();
        while (it != endpoints.end()) {
            EndPoint* ep = it->get();
            bool found = false;
            for (const uint8_t& activeEp : activeEndpoints) {
                if (ep->getEndpointID() == activeEp) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                it = endpoints.erase(it);
            } else {
                ++it;
            }
        }
    }
}

bool Device::hasEndpoint(uint8_t endpointID) {
    for (std::unique_ptr<EndPoint>& ep : endpoints) {
        if (ep->getEndpointID() == endpointID) return true;
    }
    return false;
}

EndPoint* Device::getEndpoint(const uint8_t& endpointID) {
    for (std::unique_ptr<EndPoint>& ep : endpoints) {
        if (ep->getEndpointID() == endpointID) return ep.get();
    }
    return nullptr;
}

EndPoint* Device::createEndpoint(const uint8_t& endpointID) {
    if(hasEndpoint(endpointID)) {
        LOG("%llx, endpoint exists. %d", ieeeAddr, endpointID);
        return getEndpoint(endpointID);
    }
    endpoints.push_back(std::make_unique<EndPoint>(adapter, endpointID, networkAddress, ieeeAddr, manufacturerID));
    return getEndpoint(endpointID);
}

void Device::onZclData(const MTResponse& response) {
    uint16_t groupId = response.getDataUint16("groupid");
    uint8_t endpointId = response.getDataUint8("srcendpoint");
    uint16_t clusterId = response.getDataUint16("clusterid");
    uint8_t securityUse = response.getDataUint8("securityuse");
    uint32_t timestamp = response.getDataUint32("timestamp");
    bool wasBroadcast = response.getDataUint8("wasbroadcast") == 1;
    ZCLFrameResponse zclFrameResponse(response.getDataBuffer("data"));

    // no implicit checkin for genPollCtrl data because it might interfere with the explicit checkin
    if(zclFrameResponse.getResponseCommandId() != zcl::cluster::CLUSTERS.at("genPollCtrl").ID){
        // device.implicitCheckin(); // TODO [batteryDevice-sendQueue] 
    }
    // clusterName 찾기.
    std::string clusterName = "";
    for(const auto& [clusterNm, clusterDef] : zcl::cluster::CLUSTERS){
        if(clusterDef.ID == clusterId){
            clusterName = clusterNm;
            break;
        }
    }

    // endpoint 찾기.
    EndPoint* endpoint = getEndpoint(endpointId);
    if(endpoint == nullptr){
        LOG("Data from unknown endpoint %d, network address %d", endpointId, networkAddress);
        endpoint = createEndpoint(endpointId);
    }

    LOG("groupId=%d, endpointId=%d, cluster=%s(%d), securityUse=%d, timestamp=%d, wasBroadcast=%d, zclFrameResponse={%s}", groupId, endpointId, clusterName.c_str(), clusterId, securityUse, timestamp, wasBroadcast, zclFrameResponse.toString().c_str());
    if(zclFrameResponse.getFrameType() == zcl::frame::Type::GLOBAL){
        if(zclFrameResponse.getCommandName() == "report" || zclFrameResponse.getCommandName() == "readRsp"){
            for(std::map<std::string, std::vector<uint8_t>> paramMap : zclFrameResponse.getParsedPayload_global()) {
                if(paramMap.find("status") != paramMap.end() && paramMap.at("status")[0] != zcl::Status::SUCCESS) continue;
                uint16_t attrId = utils::toUint16(paramMap.at("attrId"));
                uint8_t dataType = paramMap.at("dataType")[0];
                std::vector<uint8_t> attrData = paramMap.at("attrData");

                // EndPoint cluster attribute 업데이트.
                endpoint->updateClusterAttribute(clusterName, attrId, attrData);
            }
            LOG("FOR TEST : endpoint(%d) clusterJson=%s", endpointId, endpoint->getClusterDataToJson().dump().c_str());
            if(clusterName == "genBasic"){
                // Device 의 속성 값도 업데이트.
                updateDeviceData(*endpoint);
            }
        }
    }
    
    // Respond to enroll requests
    if(zclFrameResponse.getFrameType() == zcl::frame::Type::SPECIFIC && zclFrameResponse.getCommandName() == "enrollReq"){
        LOG("IAS - %llx responding to enroll response", ieeeAddr);
        std::vector<uint8_t> payload = DataBuilder().add(0).add(23).build();
        endpoint->requestCommand("ssIasZone", "enrollRsp", payload);
    }

    // Reponse to read requests
    if(zclFrameResponse.getFrameType() == zcl::frame::Type::GLOBAL && zclFrameResponse.getCommandName() == "read"){
        endpoint->readResponse(clusterName, zclFrameResponse);
    }

    // Handle check-in from sleeping end devices
    if(zclFrameResponse.getFrameType() == zcl::frame::Type::SPECIFIC && clusterName == "genPollCtrl" && zclFrameResponse.getCommandName() == "checkin"){
        if(checkinInterval == -1 || hasPendingRequests()){
            LOG("check in from %llx accepting fast-poll", ieeeAddr);
            // {.name = "startFastPolling", .type = DataType::BOOLEAN},
            // {.name = "fastPollTimeout", .type = DataType::UINT16},
            std::vector<uint8_t> payload = DataBuilder().add(true).add(uint16_t(0)).build();
            endpoint->requestCommand("genPollCtrl","checkinRsp",payload);

            // 체크인 주기 값이 없으면 읽어온다.
            if(checkinInterval == -1){
                try{
                    ZCLFrameResponse chkinResponse = endpoint->readAttribute("genPollCtrl", "checkinInterval");
                    checkinInterval = utils::toUint32(chkinResponse.getParsedPayload_global()[0].at("checkinInterval")) / 4; // 250ms 단위로 표현되어 있음.
                    LOG("checkinInterval from %llx: %d", ieeeAddr, checkinInterval);
                }catch(const std::exception& e){
                    checkinInterval = -1;
                }
            }

            // TODO [batteryDevice-sendQueue] : queue에 쌓인거 fastPolling true로 처리.
            // 참고herdsman code: await Promise.all(this.endpoints.map(async (e) => await e.sendPendingRequests(true)));

            LOG("check in from %llx stopping fast-poll", ieeeAddr);
            endpoint->requestCommand("genPollCtrl","fastPollStop",{});
        } else {
            LOG("check in from %llx declining fast-poll", ieeeAddr);
            std::vector<uint8_t> payload = DataBuilder().add(false).add(uint16_t(0)).build();
            endpoint->requestCommand("genPollCtrl","checkinRsp",payload);
        }
    }

    // Send a default response if necessary.
    bool isDefaultResponse = zclFrameResponse.getFrameType() == zcl::frame::Type::GLOBAL && zclFrameResponse.getCommandName() == "defaultRsp";
    bool commandHasResponse = zclFrameResponse.hasResponse();
    bool disableDefaultResponse = zclFrameResponse.getDisableDefaultResponse();
    bool disableTuyaDefaultResponse = this->manufacturerName.starts_with("_TZ"); // && process.env['DISABLE_TUYA_DEFAULT_RESPONSE']; // TODO : 확인 필요. zigbee2mqtt 에서 환경 변수를 설정하는 듯?
    bool alreadyResponded = this->lastDefaultResponseSequenceNumber == zclFrameResponse.getZclFrameTransactionId();
    if(this->type != controller::DeviceType::GREENPOWER
    && !wasBroadcast
    && !isDefaultResponse
    && !commandHasResponse
    && !disableDefaultResponse
    && !alreadyResponded
    && !disableTuyaDefaultResponse
    ) {
        try{
            this->lastDefaultResponseSequenceNumber = zclFrameResponse.getZclFrameTransactionId();
            zcl::frame::Direction direction = zclFrameResponse.getFrameType() == zcl::frame::Type::GLOBAL 
                                            ? zcl::frame::Direction::SERVER_TO_CLIENT 
                                            : zclFrameResponse.getDirection() == zcl::frame::Direction::CLIENT_TO_SERVER
                                                ? zcl::frame::Direction::SERVER_TO_CLIENT
                                                : zcl::frame::Direction::CLIENT_TO_SERVER;

            endpoint->defaultResponse(clusterName, zclFrameResponse.getCommandName(), zcl::Status::SUCCESS, direction, zclFrameResponse.getZclFrameTransactionId());
        }catch(const std::exception& e){
            LOG("Default response to %llx failed (%s)", ieeeAddr, e.what());
        }
    }

}

void Device::updateDeviceData(const EndPoint& endpoint) {
    if(endpoint.hasAttribute("genBasic", "modelId")){
        this->modelId = endpoint.getAttrDataString("genBasic", "modelId");
    }
    if(endpoint.hasAttribute("genBasic", "manufacturerName")) {
        this->manufacturerName = endpoint.getAttrDataString("genBasic", "manufacturerName");
    }
    if(endpoint.hasAttribute("genBasic", "appVersion")) {
        this->appVersion = endpoint.getAttrDataUint8("genBasic", "appVersion");
    }
    if(endpoint.hasAttribute("genBasic", "zclVersion")) {
        this->zclVersion = endpoint.getAttrDataUint8("genBasic", "zclVersion");
    }
    if(endpoint.hasAttribute("genBasic", "powerSource")){
        uint8_t powerSourceId = endpoint.getAttrDataUint8("genBasic", "powerSource");
        if(powerSourceId < zcl::POWER_SOURCES.size()) this->powerSource = zcl::POWER_SOURCES.at(powerSourceId);
    }
    if(endpoint.hasAttribute("genBasic", "stackVersion")) {
        this->stackVersion = endpoint.getAttrDataUint8("genBasic", "stackVersion");
    }
    if(endpoint.hasAttribute("genBasic", "dateCode")) {
        this->dateCode = endpoint.getAttrDataString("genBasic", "dateCode");
    }
    if(endpoint.hasAttribute("genBasic", "swBuildId")) {
        this->swBuildId = endpoint.getAttrDataString("genBasic", "swBuildId");
    }
    if(endpoint.hasAttribute("genBasic", "hwVersion")) {
        this->hwVersion = endpoint.getAttrDataUint8("genBasic", "hwVersion");
    }
    LOG("FOR TEST : DeviceData(%d/%04x) modelId=%s, manufacturerName=%s, appVersion=%d, zclVersion=%d, powerSource=%s, stackVersion=%d, dateCode=%s, swBuildId=%s, hwVersion=%d", this->networkAddress, this->networkAddress, this->modelId.c_str(), this->manufacturerName.c_str(), this->appVersion, this->zclVersion, this->powerSource.c_str(), this->stackVersion, this->dateCode.c_str(), this->swBuildId.c_str(), this->hwVersion);
}

std::vector<uint8_t> Device::getEndpointIds() {
    std::vector<uint8_t> endpointIds;
    for(const std::unique_ptr<EndPoint>& ep : endpoints) {
        endpointIds.push_back(ep->getEndpointID());
    }
    return endpointIds;
}

void Device::TestRequestZcl(const uint8_t& endpointID, const std::string& clusterName, const std::string& commandName, const std::vector<int32_t>& payload) {
    EndPoint* testEndpoint = getEndpoint(endpointID);
    if(testEndpoint == nullptr){
        LOG("Endpoint not found. %d", endpointID);
        return;
    }
    std::vector<uint8_t> payloadBytes;
    for(int32_t value : payload){
        payloadBytes.push_back(static_cast<uint8_t>(value));
    }
    LOG("FOR TEST : endpoint(%d) cluster=%s, command=%s, payload=%s", endpointID, clusterName.c_str(), commandName.c_str(), utils::hexString(payloadBytes).c_str());
    testEndpoint->requestCommand(clusterName, commandName, payloadBytes);
}

bool Device::hasPendingRequests() {
    // TODO [batteryDevice-sendQueue]
    return false;
}
