#include "adapter/ZigbeeNVAdapter.h"

ZigbeeNVAdapter::ZigbeeNVAdapter(ZigbeeNetworkProcessor* znp) 
    : znp(znp) {
}

ZigbeeNVAdapter::~ZigbeeNVAdapter() {
}

void ZigbeeNVAdapter::init() {
    MTResponseNV response = readNV(zstack::nv::ItemId::NWKKEY);
    if(response.isValid()) {
        if(response.getLen() == 24) {
            m_isAlignmentRequired = true;
        }
    }
}

MTResponseNV ZigbeeNVAdapter::readNV(const uint16_t& id) {
    // id를 상위/하위 바이트로 분리
    uint8_t idHi = (id >> 8) & 0xFF;  // 상위 바이트
    uint8_t idLo = id & 0xFF;         // 하위 바이트

    uint16_t length = getNVLength(id);
    if(length == 0) {
        return MTResponseNV({});
    }
    
    // {"id", 2},
    // {"offset", 2},
    return MTResponseNV(znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvReadExt", {idHi, idLo, 0, 0}));
}

void ZigbeeNVAdapter::writeNV(const uint16_t& id, const std::vector<uint8_t>& data) {
    // TODO : data가 하나의 데이터가 아닌 여러개의 데이터 조합일 때 각 데이터마다 정렬(2바이트 단위의 크기로 맞추기)이 필요함.
    // TODO : 정렬 이거 필요한거여???
    // 정렬하기란? - nv 데이터 크기가 홀수인 경우 정렬(2바이트 단위로 크기 맞춤)을 위해 0 패딩 추가
    std::vector<uint8_t> dataWithAlignment = data;
    // if (m_isAlignmentRequired && data.size() % 2 == 1) {
    //     dataWithAlignment.push_back(0);
    // }

    uint8_t idHi = (id >> 8) & 0xFF;
    uint8_t idLo = id & 0xFF;
    uint8_t lengthHi = (dataWithAlignment.size() >> 8) & 0xFF;
    uint8_t lengthLo = dataWithAlignment.size() & 0xFF;

    uint16_t length = getNVLength(id);
    if(length == 0) {
        // nv memory data init.
        std::vector<uint8_t> params = {idHi, idLo, lengthHi, lengthLo, static_cast<uint8_t>(dataWithAlignment.size())};
        params.insert(params.end(), dataWithAlignment.begin(), dataWithAlignment.end());
        MTResponse responseInit = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvItemInit", params);
        /** "osalNvItemInit" Response Status
         * 0x00 = Item already exists, no action taken
         * 0x09 = Success, item created and initialized
         * 0x0A = Initialization failed, item not created
         */
        if(responseInit.getDataInt8("status") != 9) {
            throw std::runtime_error("Failed to initialize NV memory for id: " + std::to_string(id));
        }
    }

    std::vector<uint8_t> writeParams = {idHi, idLo, 0, 0, lengthHi, lengthLo};
    writeParams.insert(writeParams.end(), dataWithAlignment.begin(), dataWithAlignment.end());
    MTResponse responseWrite = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvWriteExt", writeParams);
    /** "osalNvWriteExt" Response Status
     * 0x00 = Success
     * 0x01 = Failure
     */
    if(responseWrite.getDataInt8("status") != 0) {
        throw std::runtime_error("Failed to write NV memory for id: " + std::to_string(id));
    }
}

uint16_t ZigbeeNVAdapter::getNVLength(const uint16_t& id) {
    uint8_t idHi = (id >> 8) & 0xFF;
    uint8_t idLo = id & 0xFF;
    MTResponse respLength = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvLength", {idHi, idLo});
    uint16_t length = respLength.getDataUint16("length");
    return length;
}

void ZigbeeNVAdapter::deleteNV(const uint16_t& id) {
    /** Response Status
     * 0x00 = Success, the item was deleted
     * 0x09 = No action taken, item did not exist
     * 0x0A = Failure, item was not deleted
     * 0x0C = Bad length, item was not deleted
     */
    uint16_t length = getNVLength(id);
    if(length > 0) {
        uint8_t idHi = (id >> 8) & 0xFF;
        uint8_t idLo = id & 0xFF;
        uint8_t lengthHi = (length >> 8) & 0xFF;
        uint8_t lengthLo = length & 0xFF;
        MTResponse response = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvDelete", {idHi, idLo, lengthHi, lengthLo});
        if(response.getDataInt8("status") != 0 && response.getDataInt8("status") != 9) {
            throw std::runtime_error("Failed to delete NV memory for id: " + std::to_string(id));
        }
    }
}

void ZigbeeNVAdapter::updateNV(const uint16_t& id, const std::vector<uint8_t>& newData) {
    MTResponseNV response = readNV(id);
    bool isUpdate = false;
    // 기존 데이터가 없거나 유효하지 않은 경우 업데이트
    if (!response.isValid()) {
        isUpdate = true;
    }else{
        std::vector<uint8_t> currentData = response.getNVData();
        // 수신 데이터가 너무 짧으면 업데이트 (최소 3바이트: status + len + data 필요) ; 아마 이경우는 없을 듯.
        if (currentData.size() < 3) {
            isUpdate = true;
        }else{
            std::vector<uint8_t> currentDataContent(currentData.begin() + 3, currentData.end());
            // status와 len을 제외한 실제 데이터만 비교
            if (currentDataContent != newData) {
                isUpdate = true;
            }
        }
    }
    if(isUpdate) {
        writeNV(id, newData);
    }
}

void ZigbeeNVAdapter::updateCommissioningNV() {
    updateNV(zstack::nv::ItemId::STARTUP_OPTION, {0x00});
    updateNV(zstack::nv::ItemId::LOGICAL_TYPE, {static_cast<uint8_t>(zstack::DeviceLogicalType::COORDINATOR)});
    updateNV(zstack::nv::ItemId::ZDO_DIRECT_CB, {0x01});
    uint32_t allChannels = static_cast<uint32_t>(zstack::ZigbeeChannel::ALL_CHANNELS);
    std::vector<uint8_t> channelBytes = {
        static_cast<uint8_t>((allChannels >> 24) & 0xFF),  // 상위 바이트
        static_cast<uint8_t>((allChannels >> 16) & 0xFF),
        static_cast<uint8_t>((allChannels >> 8) & 0xFF),
        static_cast<uint8_t>(allChannels & 0xFF)           // 하위 바이트
    };
    updateNV(zstack::nv::ItemId::CHANLIST, channelBytes);
    updateNV(zstack::nv::ItemId::PANID, {0xFF, 0xFE});
    std::vector<uint8_t> randExtPANID;
    for(int i = 0; i < 8; i++) {
        randExtPANID.push_back(static_cast<uint8_t>(rand() % 256));
    }
    updateNV(zstack::nv::ItemId::EXTENDED_PAN_ID, randExtPANID);
    updateNV(zstack::nv::ItemId::APS_USE_EXT_PANID, randExtPANID);
    
    // TODO : 네트워크 키 설정은 안하는 것이 맞는 듯.
    updateNV(zstack::nv::ItemId::PRECFGKEYS_ENABLE, {0x00}); //disable.
    // updateNV(zstack::nv::ItemId::PRECFGKEY, {});
}

bool ZigbeeNVAdapter::checkConfigured() {
    MTResponseNV response = readNV(zstack::nv::ItemId::ZNP_HAS_CONFIGURED_ZSTACK3);
    bool isConfigured = false;
    if(response.isValid() && response.getNVData()[0] == 0x44) {
        isConfigured = true;
    }
    return isConfigured;
}

void ZigbeeNVAdapter::writeConfigurationFlag() {
    updateNV(zstack::nv::ItemId::ZNP_HAS_CONFIGURED_ZSTACK3, {0x44});
}