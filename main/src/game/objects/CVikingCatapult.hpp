/* game/objects/CVikingCatapult.hpp - CVikingCatapult (RTTI name; its mixin pair is at vtable 0x5C9F48). The Viking kind of the
   catapult: the object is a CCatapult, and this class holds no fields of its own that are named yet. Only the getter is
   rebuilt here: ReturnKindWord (0x464780) returns the dword at 0x62C214, a constant of the Viking kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CVIKINGCATAPULT_HPP
#define S4R_CVIKINGCATAPULT_HPP

#include "msvc6.h"

namespace game::simulation {

class CVikingCatapult {
public:
    /* 0x464780 (thiscall, no arguments; ret 0): returns the dword at 0x62C214 (the Viking kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
    /* 0x4647C0 (thiscall, no arguments; ret 0): the Viking body. A jump to CCatapult::DtorBody (0x463830) with the same this. */
    void DtorBody();
};

}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnKindWord(game::simulation::CVikingCatapult *self); /* 0x464780 (thiscall, ret 0) */
void CC_THISCALL S4R_CVikingCatapult_DtorBody(game::simulation::CVikingCatapult *self); /* 0x4647C0 (thiscall, ret 0) */

#endif
