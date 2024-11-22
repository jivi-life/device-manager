#ifndef ZSTACK_COMMON_H
#define ZSTACK_COMMON_H

namespace zstack {
    enum DeviceStates {
        HOLD = 0,
        INIT = 1,
        NWK_DISC = 2,
        NWK_JOINING = 3,
        NWK_REJOIN = 4,
        END_DEVICE_UNAUTH = 5,
        END_DEVICE = 6,
        ROUTER = 7,
        COORD_STARTING = 8,
        ZB_COORD = 9,
        NWK_ORPHAN = 10,
    };
} // namespace zstack

#endif // ZSTACK_COMMON_H
