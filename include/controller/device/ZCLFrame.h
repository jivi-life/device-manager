#ifndef ZCLFRAME_H
#define ZCLFRAME_H

#include <vector>
#include <string>
#include <optional>
#include "zigbeespec/zcl.h"
#include "util/utils.h"
#include "zigbeespec/zstack.h"
class ZCLFrame {
    public:
        // ZCLFrameResponse 생성자에서 사용하기 위해 기본 생성자.
        ZCLFrame();
        ZCLFrame(std::string clusterName, std::string commandName, zcl::frame::Type frameType, zcl::frame::Direction direction, std::vector<uint8_t> data, zcl::requestZclOption option = zcl::requestZclOption()); // Client to Server. 요청 데이터를 생성.
        std::vector<uint8_t> getFrameData() const;
        uint8_t getFrameLength() const;

        zcl::frame::Type getFrameType() const;
        zcl::frame::Direction getDirection() const;
        bool getDisableDefaultResponse() const;
        uint8_t getZclFrameTransactionId() const;
        uint8_t getCommandIdentifier() const;
        std::string getCommandName() const;

        bool hasResponse() const;
        uint8_t getResponseCommandId() const;

        bool isValid() const;

        std::string toString() const;
    protected:
        bool isValidData = true;
        std::vector<uint8_t> requestData;
        
        std::vector<uint8_t> zclFrameHeader;
        std::vector<uint8_t> zclFramePayload;

        zcl::cluster::CommandDefinition commandDefinition;
        
        // zclFrameHeader 를 구성하는 데이터들.
        zcl::frame::Type frameType;
        bool manufacturerSpecific;
        zcl::frame::Direction direction;
        bool disableDefaultResponse;
        std::optional<uint16_t> manufacturerCode;
        uint8_t transactionSequenceNumber;
        uint8_t commandIdentifier; // zcl command id. zcl::cluster::GLOBALCOMMANDS 의 ID
        std::string commandName;

        void createRequestHeader();
        void createRequestPayload();

        uint16_t getZclDataTypeLength(zcl::DataType dataType) const;

        bool isNeedLE(zcl::DataType dataType) const;
        bool isNeedLE(uint8_t dataType) const;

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
