/* game/objects/CMayaWarShip.hpp - CMayaWarShip (RTTI name; primary vtable 0x5CB544, slot 0). The Maya kind of the warship:
   the object is a CWarShip, and this class holds no fields of its own that are named yet. Only the kind getter is rebuilt here:
   ReturnKindWord (0x46DB70) returns the dword at 0x62C518, a constant of the Maya kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CMAYAWARSHIP_HPP
#define S4R_CMAYAWARSHIP_HPP

#include "msvc6.h"

namespace game::simulation {

class CMayaWarShip {
public:
    /* 0x46DB70 (thiscall, no arguments; ret 0; virtual slot 0 of CMayaWarShip 0x5CB544): returns the dword at 0x62C518 (the
       Maya kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
};

}

uint32_t CC_THISCALL S4R_CMayaWarShip_ReturnKindWord(game::simulation::CMayaWarShip *self); /* 0x46DB70 (thiscall, ret 0) */

#endif
