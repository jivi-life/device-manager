#include "controller/device/Device.h"
Device::Device(device::DeviceType type, uint64_t ieeeAddr, uint16_t networkAddress, bool interviewCompleted) {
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

void Device::setType(const device::DeviceType& type) {
    this->type = type;
}

void Device::setNetworkAddress(const uint16_t& networkAddress) {
    this->networkAddress = networkAddress;
}

void Device::setID(const uint32_t& id) {
    this->ID = id;
}

void Device::setManufacturerName(const std::string& manufacturerName) {
    this->manufacturerName = manufacturerName;
}

void Device::setPowerSource(const std::string& powerSource) {
    this->powerSource = powerSource;
}

void Device::setModelID(const std::string& modelID) {
    this->modelID = modelID;
}

void Device::setApplicationVersion(const uint32_t& applicationVersion) {
    this->applicationVersion = applicationVersion;
}

void Device::setEndpoints(const std::vector<EndPoint>& endpoints) {
    this->endpoints = endpoints;
}

void Device::setStackVersion(const uint32_t& stackVersion) {
    this->stackVersion = stackVersion;
}

void Device::setZclVersion(const uint32_t& zclVersion) {
    this->zclVersion = zclVersion;
}

void Device::setHardwareVersion(const uint32_t& hardwareVersion) {
    this->hardwareVersion = hardwareVersion;
}

void Device::setDateCode(const std::string& dateCode) {
    this->dateCode = dateCode;
}

void Device::setSoftwareBuildID(const std::string& softwareBuildID) {
    this->softwareBuildID = softwareBuildID;
}

void Device::setInterviewCompleted(const bool& interviewCompleted) {
    this->interviewCompleted = interviewCompleted;
}

void Device::setMeta(const std::map<std::string, std::string>& meta) {
    this->meta = meta;
}

void Device::setCheckinInterval(const uint32_t& checkinInterval) {
    this->checkinInterval = checkinInterval;
}

void Device::setPendingRequestTimeout(const uint32_t& pendingRequestTimeout) {
    this->pendingRequestTimeout = pendingRequestTimeout;
}

void Device::updateLastSeen() {
    this->lastSeen = utils::getCurrentTimestamp();
}

// Getters
uint32_t Device::getID() const {
    return ID;
}

device::DeviceType Device::getType() const {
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

std::string Device::getManufacturerName() const {
    return manufacturerName;
}

std::string Device::getPowerSource() const {
    return powerSource;
}

std::string Device::getModelID() const {
    return modelID;
}

uint32_t Device::getApplicationVersion() const {
    return applicationVersion;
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
    return hardwareVersion;
}

std::string Device::getDateCode() const {
    return dateCode;
}

std::string Device::getSoftwareBuildID() const {
    return softwareBuildID;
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
        LOG("Interview already in progress for %d", ieeeAddr);
        throw std::runtime_error("Interview already in progress for " + std::to_string(ieeeAddr));
    }

    std::exception_ptr err;
    interviewing = true;
    LOG("Interview - start device %d", ieeeAddr);
    try {
        interviewInternal();
        LOG("Interview - completed for device %d", ieeeAddr);
        interviewCompleted = true;
    } catch (const std::exception& e) {
        LOG("Interview - failed for device %d with error %s", ieeeAddr, e.what());
        err = std::current_exception();
    }
    interviewing = false;

    if(err) {
        std::rethrow_exception(err);
    }
}

void Device::interviewInternal() {
    /** 1) Node Descriptor **/
    LOG("Interview - request node descriptor for device %16x", ieeeAddr);
    if(manufacturerID == 0xFFFF || type == device::DeviceType::UNKNOWN) requestNodeDescriptor();
    if(manufacturerID == 0xFFFF || type == device::DeviceType::UNKNOWN) throw std::runtime_error("Interview failed because cannot get Node Descriptor for device " + std::to_string(ieeeAddr));
    
    if(manufacturerID == 4619 && type == device::DeviceType::ENDDEVICE) {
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
    LOG("Interview - request active endpoints for device %16x", ieeeAddr);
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
    LOG("Interview - completed adding active endpoints for device %d, next step: update endpoints info", ieeeAddr);

    for(EndPoint& ep : endpoints) {
        ep.updateSimpleDescriptor();
        if(ep.isSupportInputCluster("genBasic")) {
            // TODO : 아래 값을 읽어와서 값 세팅.
            // 'modelID'
            // 'manufacturerName'
            // 'applicationVersion'
            // 'zclVersion'
            // 'powerSource'
            // 'stackVersion'
            // 'dateCode'
            // 'softwareBuildID'
            // 'hardwareVersion'
            ep.readAttributes("genBasic", {"modelID", "manufacturerName", "applicationVersion", "zclVersion", "powerSource", "stackVersion", "dateCode", "softwareBuildID", "hardwareVersion"});

        }

        // Enroll IAS device
        if(ep.isSupportInputCluster("ssIasZone")) {
            // TODO : herdsman code 의 enrollIASDevice 참고해서 구현 필요.
        }
    }
    // Bind poll control
    for(EndPoint& ep : endpoints) {
        if(ep.isSupportInputCluster("genPollCtrl")) {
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
                type = device::DeviceType::COORDINATOR;
                break;
            case 1:
                type = device::DeviceType::ROUTER;
                break;
            case 2:
                type = device::DeviceType::ENDDEVICE;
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
                endpoints.push_back(EndPoint(adapter, epID, networkAddress, ieeeAddr));
            }
        }
        // 사라진 엔드포인트를 제거합니다. (예를 들어 사용자 정의 장치의 경우).
        for (auto it = endpoints.begin(); it != endpoints.end();) {
            bool found = false;
            for (const auto& activeEp : activeEndpoints) {
                if (it->ID == activeEp) {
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
        if (ep.ID == endpointID) return true;
    }
    return false;
}
