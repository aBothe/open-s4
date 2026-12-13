/* game/roles/CWarriorBehavior.hpp - CWarriorBehavior (RTTI vtable 0x5CC704): the warrior behaviour, a mixin sub-object.
   The soldier's role (CSoldierRole) embeds it at its +0x30; the catapult and the warship embed their own mixins (see
   docs/remaining-vehicles-ships.md). Only the constructor is rebuilt here. The sub-object at +4 (vtable 0x778A68) is not
   named yet. */
#ifndef S4R_CWARRIORBEHAVIOR_HPP
#define S4R_CWARRIORBEHAVIOR_HPP

#include "msvc6.h"

namespace game {
namespace roles {

class CWarriorBehavior {
public:
    /* 0x47B320 (thiscall, no arguments; ret 0; returns this): the constructor. Stores the vtable 0x5CC704 at +0 and the
       embedded sub-object at +4 (vtable 0x778A68), and zeroes its dwords +8 to +0x14. */
    CWarriorBehavior *Construct();
};

}
}

/* the hook entry (thiscall) */
game::roles::CWarriorBehavior *CC_THISCALL S4R_CWarriorBehavior_Construct(game::roles::CWarriorBehavior *self);

#endif
