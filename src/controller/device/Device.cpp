#include "controller/device/Device.h"

Device::Device(controller::DeviceType type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted) {
    this->type = type;
    this->ieeeAddr = ieeeAddr;
    this->networkAddress = networkAddress;
    this->interviewCompleted = interviewCompleted;
}

Device::~Device() {
    // TODO : device 백업 데이터 저장 : backup 저장 메소드 작성해서 호출 하도록.
}

// Setters
void Device::setAdapter(ZigbeeAdapter* adapter) {
    this->adapter = adapter;
}

void Device::setNetworkAddress(const uint16_t& networkAddress) {
    this->networkAddress = networkAddress;
}

void Device::updateLastSeen() {
    this->lastSeen = utils::getCurrentTimestamp();
}

// Getters
uint32_t Device::getID() const {
    return ID;
}

controller::DeviceType Device::getType() const {
    return type;
}

uint64_t Device::getIEEEAddress() const {
    return ieeeAddr;
}

uint16_t Device::getNetworkAddress() const {
    return networkAddress;
}

uint16_t Device::getManufacturerID() const {
    return manufacturerID;
}

std::string Device::getPowerSource() const {
    return powerSource;
}

std::vector<EndPoint> Device::getEndpoints() const {
    return endpoints;
}

uint32_t Device::getStackVersion() const {
    return stackVersion;
}

uint32_t Device::getZclVersion() const {
    return zclVersion;
}

uint32_t Device::getHardwareVersion() const {
    return hwVersion;
}

std::string Device::getDateCode() const {
    return dateCode;
}

std::string Device::getSoftwareBuildID() const {
    return swBuildId;
}

bool Device::getInterviewCompleted() const {
    return interviewCompleted;
}

std::map<std::string, std::string> Device::getMeta() const {
    return meta;
}

uint32_t Device::getLastSeen() const {
    return lastSeen;
}

uint32_t Device::getCheckinInterval() const {
    return checkinInterval;
}

uint32_t Device::getPendingRequestTimeout() const {
    return pendingRequestTimeout;
}

// 장치 인터뷰 진행.
void Device::startInterview() {
    if(interviewing) {
        LOG("Interview already in progress for %llx", ieeeAddr);
        throw std::runtime_error("Interview already in progress for " + std::to_string(ieeeAddr));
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

    // TODO : 상위 코드에서 예외 처리 필요.
    // if(err) {
    //     std::rethrow_exception(err);
    // }
}

void Device::interviewInternal() {
    /** 1) Node Descriptor **/
    LOG("Interview - request node descriptor for device %llx", ieeeAddr);
    if(manufacturerID == 0xFFFF || type == controller::DeviceType::UNKNOWN) requestNodeDescriptor();
    if(manufacturerID == 0xFFFF || type == controller::DeviceType::UNKNOWN) throw std::runtime_error("Interview failed because cannot get Node Descriptor for device " + std::to_string(ieeeAddr));
    
    if(manufacturerID == 4619 && type == controller::DeviceType::ENDDEVICE) {
        // Tuya 엔드 디바이스가 페어링할 시간을 줍니다. 그렇지 않으면 즉시 연결이 끊어집니다.
        LOG("Interview - Detected Tuya end device, waiting 10 seconds...");
        sleep(10);
    }else if (manufacturerID == 0 || manufacturerID == 4098) {
        // 잠재적인 Tuya 장치로, 일부는 빨리 슬립모드로 들어가므로 modelId와 manufacturerName을 빠르게 읽어야 함
        // 장치가 응답하는 경우 endpoint와 modelID/manufacturerName가 controller.onZclOrRawData()에서 설정됨
        LOG("Interview - Detected potential Tuya end device, reading modelID and manufacturerName...");
        // TODO : 아래의 herdsman 코드 참고해서 구현 필요.
        //     try {
        //         const endpoint = Endpoint.create(1, undefined, undefined, [], [], this.networkAddress, this.ieeeAddr);
        //         const result = await endpoint.read('genBasic', ['modelId', 'manufacturerName'], {sendPolicy: 'immediate'});

        //         for (const key in result) {
        //             Device.ReportablePropertiesMapping[key].set(result[key], this);
        //         }
        //     } catch (error) {
        //         /* istanbul ignore next */
        //         logger.debug(`Interview - Tuya read modelID and manufacturerName failed (${error})`, NS);
        //     }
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
            throw std::runtime_error("Interview - Failed to request active endpoints for device " + std::to_string(ieeeAddr) + ", error: " + e.what());
        }
    }
    if(!isRequestActiveEndpointsSuccess) {
        throw std::runtime_error("Interview - Failed can not get active endpoints " + std::to_string(ieeeAddr));
    }
    LOG("Interview - adding active endpoints for device %llx, next step: update endpoints info", ieeeAddr);

    for(EndPoint& ep : endpoints) {
        ep.updateSimpleDescriptor();
        if(ep.isSupportInputCluster("genBasic")) {
            LOG("Interview - read genBasic attributes. %llx, endpoint %d", ieeeAddr, ep.endpointID);
            ep.readGenBasic();
            LOG("FOR TEST : Clusters: %s", ep.clusters.dump().c_str());
            if(ep.clusters.contains("modelId")) this->modelId = ep.clusters["modelId"].get<std::string>();
            if(ep.clusters.contains("manufacturerName")) this->manufacturerName = ep.clusters["manufacturerName"].get<std::string>();
            if(ep.clusters.contains("appVersion")) this->appVersion = ep.clusters["appVersion"].get<uint32_t>();
            if(ep.clusters.contains("zclVersion")) this->zclVersion = ep.clusters["zclVersion"].get<uint32_t>();
            if(ep.clusters.contains("powerSource")){
                uint8_t powerSourceId = ep.clusters["powerSource"].get<uint8_t>();
                if(powerSourceId < zcl::POWER_SOURCES.size()) this->powerSource = zcl::POWER_SOURCES.at(powerSourceId);
            }
            if(ep.clusters.contains("stackVersion")) this->stackVersion = ep.clusters["stackVersion"].get<uint32_t>();
            if(ep.clusters.contains("dateCode")) this->dateCode = ep.clusters["dateCode"].get<std::string>();
            if(ep.clusters.contains("swBuildId")) this->swBuildId = ep.clusters["swBuildId"].get<std::string>();
            if(ep.clusters.contains("hwVersion")) this->hwVersion = ep.clusters["hwVersion"].get<uint32_t>();
        }

        // Enroll IAS device : 보안 및 안전 관련 장치를 지원하기 위해 설계된 클러스터
        if(ep.isSupportInputCluster("ssIasZone")) {
            LOG("Interview - enroll IAS device. %llx, endpoint %d", ieeeAddr, ep.endpointID);
            // TODO : herdsman code 의 enrollIASDevice 참고해서 구현 필요.
        }
    }
    // Bind poll control : 에너지 효율적인 네트워크 동작을 지원하기 위해 설계된 클러스터, 폴링 간격 등을 설정하는 클러스터
    for(EndPoint& ep : endpoints) {
        if(ep.isSupportInputCluster("genPollCtrl")) {
            LOG("Interview - bind poll control. %llx, endpoint %d", ieeeAddr, ep.endpointID);
            // TODO : herdsman code 의 bindPollControl 참고해서 구현 필요.
        }
    }
}

// 장치 노드 디스크립터 요청.
// 장치 제조사, 타입 정보를 읽어온다.
void Device::requestNodeDescriptor() {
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
}

void Device::requestActiveEndpoints() {
    // "activeEpReq" 는 "activeEpRsp" 응답을 받는다.
    MTResponse response = adapter->requestZDO("activeEpReq", DataBuilder().add(networkAddress).add(networkAddress).build());
    if(response.isValid() && response.getDataUint8("status") == 0){
        std::vector<uint8_t> activeEndpoints = response.getDataListUint8("activeeplist");
        for(uint8_t epID : activeEndpoints){
            // 0번 엔드포인트는 ZCL에 의하면 유효하지 않으므로 무시.
            if (epID != 0 && !hasEndpoint(epID)) {
                LOG("%llx Device - Add new endpoint %d", ieeeAddr, epID);
                endpoints.push_back(EndPoint(adapter, epID, networkAddress, ieeeAddr));
            }
        }
        // 사라진 엔드포인트를 제거합니다. (예를 들어 사용자 정의 장치의 경우).
        for (auto it = endpoints.begin(); it != endpoints.end();) {
            bool found = false;
            for (const auto& activeEp : activeEndpoints) {
                if (it->endpointID == activeEp) {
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
    for (const EndPoint& ep : endpoints) {
        if (ep.endpointID == endpointID) return true;
    }
    return false;
}
