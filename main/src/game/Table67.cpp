/* game/Table67.cpp - 0x455720 (see the header). The index is 67 * a + b: edx = 33 * a, then (b + a) + 2 * edx = b + 67 * a. */
#include "s4.h"
#include "game/Table67.hpp"

namespace game::simulation {

/* 0x455720 (thiscall, two arguments; ret 8) */
uint32_t Table67Lookup(void *self, uint32_t a, uint32_t b)
{
    const uint32_t index = b + 67 * a;
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x1C + index * 4);
}

}

CC_THISCALL uint32_t S4R_Table67Lookup(void *self, unsigned a, unsigned b)
{
    return game::simulation::Table67Lookup(self, a, b);
}
