/* game/Table67.hpp - a lookup in a table of dwords with 67 columns (the table is the `this` of the call; its class is not named
   yet). */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* 0x455720 (thiscall, two arguments: a and b; ret 8): the dword at this + 0x1C + (67 * a + b) * 4 */
uint32_t Table67Lookup(void *self, uint32_t a, uint32_t b);

}

CC_THISCALL uint32_t S4R_Table67Lookup(void *self, unsigned a, unsigned b);
