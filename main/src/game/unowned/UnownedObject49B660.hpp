/* game/unowned/UnownedObject49B660.hpp - the object of 0x49B660: its class is not known, only the fields that code reaches */
#ifndef S4R_UNOWNEDOBJECT49B660_HPP
#define S4R_UNOWNEDOBJECT49B660_HPP

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject49B660 {
    uint8_t  unknown000[0x1AC];
    uint32_t end0;      /* +0x1AC */
    uint32_t target0;   /* +0x1B0 */
    uint8_t  unknown1B4[0x1BC - 0x1B4];
    uint32_t end1;      /* +0x1BC */
    uint32_t target1;   /* +0x1C0 */
    uint8_t  unknown1C4[0x1CC - 0x1C4];
    uint32_t end2;      /* +0x1CC */
    uint32_t target2;   /* +0x1D0 */
};
static_assert(offsetof(UnownedObject49B660, end0) == 0x1AC, "end0");
static_assert(offsetof(UnownedObject49B660, target0) == 0x1B0, "target0");
static_assert(offsetof(UnownedObject49B660, end1) == 0x1BC, "end1");
static_assert(offsetof(UnownedObject49B660, target1) == 0x1C0, "target1");
static_assert(offsetof(UnownedObject49B660, end2) == 0x1CC, "end2");
static_assert(offsetof(UnownedObject49B660, target2) == 0x1D0, "target2");

}

#endif
