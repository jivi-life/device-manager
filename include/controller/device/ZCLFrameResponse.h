#ifndef ZCLFRAMERESPONSE_H
#define ZCLFRAMERESPONSE_H

#include <vector>
#include <string>
#include <map>
#include "zigbeespec/zcl.h"
#include "controller/device/ZCLFrame.h"
#include "util/utils.h"
#include "util/log.h"
class ZCLFrameResponse : public ZCLFrame {

    public:
        ZCLFrameResponse(std::vector<uint8_t> data, bool needParse = true);

        std::vector<std::map<std::string, std::vector<uint8_t>>> getParsedPayload_global() const;
        std::map<std::string, std::vector<uint8_t>> getParsedPayload_specific() const;

    private:
        std::vector<std::map<std::string, std::vector<uint8_t>>> parsedPayload_global;
        std::map<std::string, std::vector<uint8_t>> parsedPayload_specific;
        void parseParameterData();
};

#endif
