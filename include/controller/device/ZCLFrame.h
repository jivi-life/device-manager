#ifndef ZCLFRAME_H
#define ZCLFRAME_H

#include <vector>
#include <string>
#include "zigbeespec/zcl.h"
#include <mutex>
#include "util/utils.h"
#include "zigbeespec/zstack.h"
class ZCLFrame {
    public:
        // Server to Client. ZCLFrameResponse 에서 사용하는 용도. 수신한 데이터를 파싱해서 생성.
        ZCLFrame(std::vector<uint8_t> data);
        ZCLFrame(std::string commandName, std::vector<uint8_t> data); // Client to Server. 요청 데이터를 생성.
        std::vector<uint8_t> getFrameData() const;
        uint8_t getFrameLength() const;

        void setFrameType(zcl::frame::Type frameType);
        void setManufacturerSpecific(bool manufacturerSpecific);
        void setDirection(zcl::frame::Direction direction);
        void setDisableDefaultResponse(bool disableDefaultResponse);

        zcl::frame::Type getFrameType() const;
        zcl::frame::Direction getDirection() const;
        bool getDisableDefaultResponse() const;
        uint8_t getZclFrameTransactionId() const;
        uint8_t getCommandIdentifier() const;

        bool hasResponse() const;
        uint8_t getResponseCommandId() const;

    protected:
        std::vector<uint8_t> requestData;
        
        std::vector<uint8_t> zclFrameHeader;
        std::vector<uint8_t> zclFramePayload;

        zcl::CommandDefinition commandDefinition;
        
        // zclFrameHeader 를 구성하는 데이터들.
        zcl::frame::Type frameType;
        bool manufacturerSpecific;
        zcl::frame::Direction direction;
        bool disableDefaultResponse;
        uint16_t manufacturerCode;
        uint8_t transactionSequenceNumber;
        uint8_t commandIdentifier; // zcl command id. zcl::COMMANDSINFO 의 ID
        std::string commandName;

        void createRequestHeader();
        void createRequestPayload();

        uint8_t getZclDataTypeLength(zcl::DataType dataType) const;

    private:
        // transaction sequence number
        static uint8_t zclFrameTransactionId;
        static std::mutex zclFrameTransactionIdMutex;
        static uint8_t getNextZclFrameTransactionId() {
            std::lock_guard<std::mutex> lock(zclFrameTransactionIdMutex);
            return zclFrameTransactionId++;
        }

};

#endif // ZCLFRAME_H
