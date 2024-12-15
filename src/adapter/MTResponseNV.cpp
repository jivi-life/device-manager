// MTResponse for Non-volatile memory.
#include "adapter/MTResponseNV.h"

MTResponseNV::MTResponseNV(const std::vector<uint8_t>& data) : MTResponse(data) {
    nvResponseInit();
}

MTResponseNV::MTResponseNV(const MTResponse& response) : MTResponse(response) {
    nvResponseInit();
}

void MTResponseNV::nvResponseInit() {
    m_status = getDataInt8("status");
    m_len = getDataInt8("len");
    recheckValidity();
}

// "osalNvReadExt" response.
// {"status", ParameterType::UINT8}, // 0x00 = Success, 0x01 = Failure
// {"len", ParameterType::UINT8},
// {"value", ParameterType::BUFFER},
void MTResponseNV::recheckValidity() {
    if(isValid()) {
        if(m_status != 0 || m_len == 0) {
            m_isValid = false;
        }
    }
}

uint8_t MTResponseNV::getLen() const {
    return m_len;
}

std::vector<uint8_t> MTResponseNV::getNVData() const {
    if(isValid()) {
        return getDataBuffer("value", m_len);
    }
    return {};
}

std::vector<uint8_t> MTResponseNV::getNIBData(std::string nibKey) const {
    if(isValid()) {
        uint16_t offset = 0;
        auto it = std::find_if(zstack::nv::NIB_ATTRIBUTES.begin(), 
                              zstack::nv::NIB_ATTRIBUTES.end(),
                              [&offset, &nibKey](const auto& attr) {
                                  if (attr.name == nibKey) {
                                      return true;
                                  }
                                  offset += attr.size();
                                  return false;
                              });
                              
        if (it != zstack::nv::NIB_ATTRIBUTES.end()) {
            std::vector<uint8_t> nvData = getNVData();
            if (offset + it->size() <= nvData.size()) {
                return utils::convertToLittleEndian(std::vector<uint8_t>(nvData.begin() + offset, nvData.begin() + offset + it->size()), it->type);
            }
        }
    }
    return {};
}

uint16_t MTResponseNV::getNIBDataInt(std::string nibKey) const {
    if(isValid()) {
        std::vector<uint8_t> nibData = getNIBData(nibKey);
        if(nibData.size() == 1) {
            return nibData[0];
        }else if(nibData.size() == 2) {
            return nibData[0] << 8 | nibData[1];
        }else{
            LOG("ERROR: getNIBDataInt(%s) - invalid data size:%d", nibKey.c_str(), nibData.size());
        }
    }
    return 0;
}

bool MTResponseNV::isNIBValid() const {
    // if (!nib || nib.nwkPanId === 65535 || nib.nwkLogicalChannel === 0) {
    if(isValid() && getNIBDataInt("nwkPanId") != 0xFFFF && getNIBDataInt("nwkLogicalChannel") > 0) {
        return true;
    }
    return false;
}

