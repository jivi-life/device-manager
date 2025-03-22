#ifndef ZIGBEE_H
#define ZIGBEE_H

namespace zigbee {
    namespace device {
        enum class Type : uint8_t {
            COORDINATOR = 0,
            ROUTER = 1,
            ENDDEVICE = 2,
            UNKNOWN = 3,
            GREENPOWER = 4,
            GROUP = 5,
        };
    }

    namespace expose {
        // Type {
        //     Switch    = "switch",
        //     Lock      = "lock",
        //     Binary    = "binary",
        //     List      = "list",
        //     Numeric   = "numeric",
        //     Enum      = "enum",
        //     Text      = "text",
        //     Composite = "composite",
        //     Light     = "light",
        //     Cover     = "cover",
        //     Fan       = "fan",
        //     Climate   = "climate",
        // };
    }
}

#endif // ZIGBEE_H
