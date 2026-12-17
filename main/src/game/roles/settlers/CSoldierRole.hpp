/* game/roles/settlers/CSoldierRole.hpp - the soldier's settler role (RTTI CSoldierRole; primary vtable 0x5C967C at +0x00, the
   ISettlerRole vtable 0x5C9664 at +0x30; the five own slots of 0x5C9664 are 0x47B350, 0x45CD60, 0x45CFB0, 0x45CD90,
   0x45CF80). See CSoldierRole.cpp for the rebuilt functions and for what is still the original code.
   The base is ISelectableSettlerRole: the constructor 0x45B200 calls its constructor 0x452C70 first.
   Only the methods are declared here: the fields after the base (the constructor 0x45B200 sets them, the object size is
   not yet read from the factory call), so they are not named yet. */
#ifndef S4R_CSOLDIERROLE_HPP
#define S4R_CSOLDIERROLE_HPP

#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"

/* CSoldierRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CSoldierRole : public ISelectableSettlerRole {
public:
    /* 0x45B200 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor 0x452C70, the warrior
       behaviour mixin at +0x30 (0x47B320), a list sentinel at +0x58 (game_new 0x20 bytes), the vtables 0x5C967C at +0 and
       0x5C9664 at +0x30, and the fields zeroed. Its frame has an EH record in the original: the cleanup on an exception is
       not reproduced. The derived constructors (0x452940, 0x45D170) call it first. */
    CSoldierRole *Construct();

    /* 0x45B2A0 (thiscall, no arguments; ret 0): virtual slot 0 of the primary vtable, the role's type id (the global at
       0x62BF80). The squad leader overrides it (CSquadLeaderRole::TypeId). */
    int TypeId();

    /* 0x45B290 (thiscall, no arguments; ret 0): virtual slot 18 of the primary vtable, the soldier's kind number (7) */
    game::roles::SettlerRoleId Kind();

    /* 0x45B350 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Versions 1 and 2
       (a version of 0 or 3 or more throws, ThrowSettlerLoadError). The entity list at +0x58 (count +0x5C) is filled as in
       CThiefRole::Load. See the .cpp for the two version tails. */
    CSoldierRole &Load(msvc6::IStream &stream);
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSoldierRole *CC_THISCALL S4R_CSoldierRole_Construct(game::roles::settlers::CSoldierRole *self);
int CC_THISCALL S4R_CSoldierRole_TypeId(game::roles::settlers::CSoldierRole *self);
int CC_THISCALL S4R_CSoldierRole_Kind(game::roles::settlers::CSoldierRole *self);
void *CC_THISCALL S4R_CSoldierRole_Load(game::roles::settlers::CSoldierRole *self, void *stream);

#endif
