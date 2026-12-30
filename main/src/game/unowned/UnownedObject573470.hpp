/* game/unowned/UnownedObject573470.hpp - the object of 0x573470: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT573470_HPP
#define S4R_UNOWNEDOBJECT573470_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject573470 {
    struct Record {
        uint8_t  unknown00[0x10];
        uint32_t field10; /* +0x10 */
        uint8_t  unknown14[0x0C];
    };

    uint32_t      unknown00[2];
    const Record *records; /* +0x08 */
};
static_assert(offsetof(UnownedObject573470, records) == 0x8, "records");

}

#endif
