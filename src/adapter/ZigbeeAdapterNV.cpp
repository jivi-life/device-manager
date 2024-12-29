// Non-volatile memory adapter.
#include "adapter/ZigbeeAdapterNV.h"

ZigbeeAdapterNV::ZigbeeAdapterNV(ZigbeeNetworkProcessor* znp) 
    : znp(znp) {
}

ZigbeeAdapterNV::~ZigbeeAdapterNV() {
}

void ZigbeeAdapterNV::init() {
    MTResponseNV response = readNV(zstack::nv::ItemId::NWKKEY);
    if(response.isValid()) {
        if(response.getLen() == 24) {
            m_isAlignmentRequired = true;
        }
    }
}

MTResponseNV ZigbeeAdapterNV::readNV(const uint16_t& id) {

    uint16_t length = getNVLength(id);
    if(length == 0) {
        return MTResponseNV({});
    }
    
    // {"id", 2},
    // {"offset", 2},
    return MTResponseNV(znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvReadExt", DataBuilder().add(id).add(0).add(0).build()));
}

void ZigbeeAdapterNV::writeNV(const uint16_t& id, const std::vector<uint8_t>& data) {
    // TODO [검토] : data가 하나의 데이터가 아닌 여러개의 데이터 조합일 때 각 데이터마다 정렬(2바이트 단위의 크기로 맞추기)이 필요함. = 정렬
    // TODO [검토] : 정렬 이거 필요한거여???
    // 정렬하기란? - nv 데이터 크기가 홀수인 경우 정렬(2바이트 단위로 크기 맞춤)을 위해 0 패딩 추가
    std::vector<uint8_t> dataWithAlignment = data;
    // if (m_isAlignmentRequired && data.size() % 2 == 1) {
    //     dataWithAlignment.push_back(0);
    // }

    uint16_t dataLength = dataWithAlignment.size();
    if(dataLength > 0xFF) {
        throw std::runtime_error("NV data length is too long");
    }
    uint16_t length = getNVLength(id);
    if(length == 0) {
        // nv memory data init.
        std::vector<uint8_t> params = DataBuilder().add(id).add(dataLength).add(dataWithAlignment.size()).add(dataWithAlignment).build();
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

    std::vector<uint8_t> writeParams = DataBuilder().add(id).add(0).add(0).add(dataLength).add(dataWithAlignment).build();
    MTResponse responseWrite = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvWriteExt", writeParams);
    /** "osalNvWriteExt" Response Status
     * 0x00 = Success
     * 0x01 = Failure
     */
    if(responseWrite.getDataInt8("status") != 0) {
        throw std::runtime_error("Failed to write NV memory for id: " + std::to_string(id));
    }
}

uint16_t ZigbeeAdapterNV::getNVLength(const uint16_t& id) {
    MTResponse respLength = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvLength", DataBuilder().add(id).build());
    uint16_t length = respLength.getDataUint16("length");
    return length;
}

void ZigbeeAdapterNV::deleteNV(const uint16_t& id) {
    /** Response Status
     * 0x00 = Success, the item was deleted
     * 0x09 = No action taken, item did not exist
     * 0x0A = Failure, item was not deleted
     * 0x0C = Bad length, item was not deleted
     */
    uint16_t length = getNVLength(id);
    if(length > 0) {
        MTResponse response = znp->requestRetryWithReply(zstack::Subsystem::SYS, "osalNvDelete", DataBuilder().add(id).add(length).build());
        if(response.getDataInt8("status") != 0 && response.getDataInt8("status") != 9) {
            throw std::runtime_error("Failed to delete NV memory for id: " + std::to_string(id));
        }
    }
}

void ZigbeeAdapterNV::updateNV(const uint16_t& id, const std::vector<uint8_t>& newData) {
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

// NV 메모리에 zigbee 동작을 위한 데이터 업데이트.
void ZigbeeAdapterNV::updateCommissioningNV() {
    updateNV(zstack::nv::ItemId::STARTUP_OPTION, {0x00});
    updateNV(zstack::nv::ItemId::LOGICAL_TYPE, {static_cast<uint8_t>(zstack::DeviceLogicalType::COORDINATOR)});
    updateNV(zstack::nv::ItemId::ZDO_DIRECT_CB, {0x01});
    uint32_t allChannels = static_cast<uint32_t>(zstack::ZigbeeChannel::ALL_CHANNELS);
    updateNV(zstack::nv::ItemId::CHANLIST, DataBuilder().add(allChannels).build());

    // TODO [backup] : EXTENDED_PAN_ID와 PANID는 backup이면 이전의 EXTENDED_PAN_ID, PANID를 사용하도록 해야 함. 그리고 rand 이거 계속 같은 값 쓰는 것같음...
    uint16_t randomPANID = static_cast<uint16_t>(rand() % 0xfffe) + 1;
    updateNV(zstack::nv::ItemId::PANID, DataBuilder().add(static_cast<uint8_t>((randomPANID >> 8) & 0xFF)).add(static_cast<uint8_t>(randomPANID & 0xFF)).build());
    std::vector<uint8_t> randExtPANID;
    for(int i = 0; i < 8; i++) {
        randExtPANID.push_back(static_cast<uint8_t>(rand() % 256));
    }
    updateNV(zstack::nv::ItemId::EXTENDED_PAN_ID, randExtPANID);
    updateNV(zstack::nv::ItemId::APS_USE_EXT_PANID, randExtPANID);
    LOG("randomPANID: 0x%04X, ExtPANID: %s", randomPANID, utils::hexString(randExtPANID).c_str());
    
    // TODO [검토] : 네트워크 키 설정은 안하는 것이 맞는 듯. (보안 관련).
    // PRECFGKEY 값이 설정되고 PRECFGKEYS_ENABLE 가 enable(1) 설정 되면 연결 되려는 Device도 PRECFGKEY 값을 미리 설정해두어야 함. 즉, 보안키를 설정하도록 하면 다른 여러 제조사들의 device들과 연결이 불가능할 수 있음.
    updateNV(zstack::nv::ItemId::PRECFGKEYS_ENABLE, {0x00}); //disable.
    // updateNV(zstack::nv::ItemId::PRECFGKEY, {});
}

bool ZigbeeAdapterNV::checkConfigured() {
    MTResponseNV response = readNV(zstack::nv::ItemId::ZNP_HAS_CONFIGURED_ZSTACK3);
    bool isConfigured = false;
    if(response.isValid() && response.getNVData()[0] == 0x44) { // FOR TEST : 여기에 0x44 외 다른 값을 넣으면 항상 reset함.
        isConfigured = true;
    }
    return isConfigured;
}

void ZigbeeAdapterNV::writeConfigurationFlag() {
    updateNV(zstack::nv::ItemId::ZNP_HAS_CONFIGURED_ZSTACK3, {0x44});
}