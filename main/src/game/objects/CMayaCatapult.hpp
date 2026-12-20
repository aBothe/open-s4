/* game/objects/CMayaCatapult.hpp - CMayaCatapult (RTTI name; its mixin pair is at vtable 0x5CA04C). The Maya kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the getter is
   rebuilt here: ReturnKindWord (0x464A00) returns the dword at 0x62C218, a constant of the Maya kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CMAYACATAPULT_HPP
#define S4R_CMAYACATAPULT_HPP

#include "msvc6.h"

namespace game::simulation {

class CMayaCatapult {
public:
    /* 0x464A00 (thiscall, no arguments; ret 0): returns the dword at 0x62C218 (the Maya kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
};

}

uint32_t CC_THISCALL S4R_CMayaCatapult_ReturnKindWord(game::simulation::CMayaCatapult *self); /* 0x464A00 (thiscall, ret 0) */

#endif
