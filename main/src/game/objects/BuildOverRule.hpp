/* game/objects/BuildOverRule.hpp - BuildOverRule */
#pragma once

#include <stdint.h>

namespace game::simulation {

/* whether a building can be placed over a deco object (the byte at +0x44; the deco chunk writes it as a bool) */
enum class BuildOverRule : uint8_t {
    TooBig = 0,         /* too big to build over (the cell word of the object is cleared when it is destroyed) */
    CanBuildOver = 1,   /* a building can be placed over it */
};

} /* namespace game::simulation */
