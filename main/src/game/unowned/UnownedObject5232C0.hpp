/* game/unowned/UnownedObject5232C0.hpp - the object of 0x5232C0: its class is not known, only the fields that code reaches */
#pragma once

#include "msvc6.h"

namespace game::unowned {

struct UnownedObject5232C0 {
    uint32_t unknown00;
    uint8_t  cells[0x8000]; /* +0x04 */
};
static_assert(offsetof(UnownedObject5232C0, cells) == 0x4, "cells");

}
