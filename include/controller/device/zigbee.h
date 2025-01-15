#ifndef ZIGBEE_H
#define ZIGBEE_H

namespace zigbee {
    namespace device {
        enum Type {
            COORDINATOR = 0,
            ROUTER = 1,
            ENDDEVICE = 2,
            UNKNOWN = 3,
            GREENPOWER = 4,
            GROUP = 5,
        };
    }
}

#endif // ZIGBEE_H
