/* game/unowned/UnownedObject4FDB70.hpp - the object of 0x4FDB70: its class is not known, only the fields that code reaches */
#pragma once

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject4FDB70 {
    uint32_t unknown00[4];
    uint32_t entries[1]; /* +0x10: indexed without a check, the count is not known */
};
static_assert(offsetof(UnownedObject4FDB70, entries) == 0x10, "entries");

}
