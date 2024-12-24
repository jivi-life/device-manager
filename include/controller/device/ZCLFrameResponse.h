#ifndef ZCLFRAMERESPONSE_H
#define ZCLFRAMERESPONSE_H

#include <vector>
#include <string>
#include <map>
#include "zigbeespec/zcl.h"
#include "controller/device/ZCLFrame.h"

class ZCLFrameResponse : public ZCLFrame {

    public:
        ZCLFrameResponse(std::vector<uint8_t> data);
        
        // 필요하면 더 추가합숑
        std::map<uint8_t, std::vector<uint8_t>> getAttrData() const;
        std::vector<uint8_t> getAttrDataByAttrId(uint16_t attributeId) const;
        uint8_t getAttrDataUint8(uint16_t attributeId) const;
        uint16_t getAttrDataUint16(uint16_t attributeId) const;
        uint32_t getAttrDataUint32(uint16_t attributeId) const;
        uint64_t getAttrDataUint64(uint16_t attributeId) const;
        int8_t getAttrDataInt8(uint16_t attributeId) const;
        int16_t getAttrDataInt16(uint16_t attributeId) const;
        int32_t getAttrDataInt32(uint16_t attributeId) const;
        int64_t getAttrDataInt64(uint16_t attributeId) const;
        bool getAttrDataBoolean(uint16_t attributeId) const;
        std::string getAttrDataString(uint16_t attributeId) const;

    private:
        std::map<uint8_t, std::vector<uint8_t>> attributeData;
        void parseParameterData();
};

#endif
