/* game/roles/settlers/CSoldierRole.hpp - the soldier's settler role (RTTI CSoldierRole; primary vtable 0x5C967C at +0x00, the
   ISettlerRole vtable 0x5C9664 at +0x30; the five own slots of 0x5C9664 are 0x47B350, 0x45CD60, 0x45CFB0, 0x45CD90,
   0x45CF80). See CSoldierRole.cpp for the rebuilt functions and for what is still the original code.
   Only the methods are declared here: the fields after the ISettlerRole base (the constructor 0x45B200 sets them, the
   object size is not yet read from the factory call), so they are not named yet. */
#ifndef S4R_CSOLDIERROLE_HPP
#define S4R_CSOLDIERROLE_HPP

#include "msvc6.h"
#include "game/roles/ISettlerRole.hpp"

/* CSoldierRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CSoldierRole : public ISettlerRole {
public:
    /* 0x45B2A0 (thiscall, no arguments; ret 0): virtual slot 0 of the primary vtable, the role's type id (the global at
       0x62BF80). The squad leader overrides it (CSquadLeaderRole::TypeId). */
    int TypeId();

    /* 0x45B290 (thiscall, no arguments; ret 0): virtual slot 18 of the primary vtable, the soldier's kind number (7) */
    int Kind();
};

}
}
}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CSoldierRole_TypeId(game::roles::settlers::CSoldierRole *self);
int CC_THISCALL S4R_CSoldierRole_Kind(game::roles::settlers::CSoldierRole *self);

#endif
