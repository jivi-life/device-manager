#ifndef ZCL_FRAME_H
#define ZCL_FRAME_H

namespace zcl {
    namespace frame {
        enum Type {
            GLOBAL = 0,
            SPECIFIC = 1,
        };
        enum Direction {
            CLIENT_TO_SERVER = 0,
            SERVER_TO_CLIENT = 1,
        };
    };
};
#endif