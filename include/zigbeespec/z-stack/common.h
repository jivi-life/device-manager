#ifndef ZSTACK_COMMON_H
#define ZSTACK_COMMON_H
#include <cstdint>

namespace zstack {
    enum DeviceStates {
        HOLD = 0,
        INIT = 1,
        NWK_DISC = 2,
        NWK_JOINING = 3,
        NWK_REJOIN = 4,
        END_DEVICE_UNAUTH = 5,
        END_DEVICE = 6,
        // ROUTER = 7,
        COORD_STARTING = 8,
        ZB_COORD = 9,
        NWK_ORPHAN = 10,
    };

    enum ResetType {
        HARD = 0,
        SOFT = 1,
    };

    enum DeviceLogicalType {
        COORDINATOR = 0,
        ROUTER = 1,
        ENDDEVICE = 2,
        COMPLEX_DESC_AVAIL = 4,
        USER_DESC_AVAIL = 8,
        RESERVED1 = 16,
        RESERVED2 = 32,
        RESERVED3 = 64,
        RESERVED4 = 128,
    };

    enum ZigbeeChannel : uint32_t {
        CH_11 = 0x00000800,
        CH_12 = 0x00001000,
        CH_13 = 0x00002000,
        CH_14 = 0x00004000,
        CH_15 = 0x00008000,
        CH_16 = 0x00010000,
        CH_17 = 0x00020000,
        CH_18 = 0x00040000,
        CH_19 = 0x00080000,
        CH_20 = 0x00100000,
        CH_21 = 0x00200000,
        CH_22 = 0x00400000,
        CH_23 = 0x00800000,
        CH_24 = 0x01000000,
        CH_25 = 0x02000000,
        CH_26 = 0x04000000,
        
        // 자주 사용되는 조합을 미리 정의
        ALL_CHANNELS = 0x07FFF800,  // CH_11 ~ CH_26 모두
        DEFAULT_CHANNELS = 0x07FFF800  // 필요에 따라 기본값 조정
    };

} // namespace zstack

#endif // ZSTACK_COMMON_H
