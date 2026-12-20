/* game/objects/CVikingWarShip.hpp - CVikingWarShip (RTTI name; primary vtable 0x5CB448, slot 0). The Viking kind of the warship:
   the object is a CWarShip, and this class holds no fields of its own that are named yet. Only the kind getter is rebuilt here:
   ReturnKindWord (0x46D9A0) returns the dword at 0x62C514, a constant of the Viking kind (the name is a guess).
   Namespace game::simulation. */
#ifndef S4R_CVIKINGWARSHIP_HPP
#define S4R_CVIKINGWARSHIP_HPP

#include "msvc6.h"

namespace game::simulation {

class CVikingWarShip {
public:
    /* 0x46D9A0 (thiscall, no arguments; ret 0; virtual slot 0 of CVikingWarShip 0x5CB448): returns the dword at 0x62C514 (the
       Viking kind's constant; the name is a guess) */
    uint32_t ReturnKindWord();
};

}

uint32_t CC_THISCALL S4R_CVikingWarShip_ReturnKindWord(game::simulation::CVikingWarShip *self); /* 0x46D9A0 (thiscall, ret 0) */

#endif
