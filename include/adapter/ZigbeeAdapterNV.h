#ifndef ZIGBEE_NV_ADAPTER_H
#define ZIGBEE_NV_ADAPTER_H
#include "adapter/SerialPort.h"
#include "adapter/ZigbeeNetworkProcessor.h"
#include <vector>
#include "adapter/MTResponseNV.h"
#include "util/DataBuilder.h"


class ZigbeeAdapterNV {
public:
    explicit ZigbeeAdapterNV(ZigbeeNetworkProcessor* znp);
    ~ZigbeeAdapterNV();

    // 복사 생성자와 대입 연산자 삭제
    ZigbeeAdapterNV(const ZigbeeAdapterNV&) = delete;
    ZigbeeAdapterNV& operator=(const ZigbeeAdapterNV&) = delete;

    void init();

    MTResponseNV readNV(const uint16_t& id);
    void writeNV(const uint16_t& id, const std::vector<uint8_t>& data);
    void deleteNV(const uint16_t& id);
    void updateNV(const uint16_t& id, const std::vector<uint8_t>& newData);
    void updateCommissioningNV();
    bool checkConfigured();
    void writeConfigurationFlag();

private:
    ZigbeeNetworkProcessor* znp;
    // Write 시 2바이트 단위로 정렬이 필요한지 여부
    bool m_isAlignmentRequired = false;

    uint16_t getNVLength(const uint16_t& id);
};

#endif // ZIGBEE_NV_ADAPTER_H
