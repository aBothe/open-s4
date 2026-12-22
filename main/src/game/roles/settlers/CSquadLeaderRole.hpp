/* game/roles/settlers/CSquadLeaderRole.hpp - the squad leader's settler role (RTTI CSquadLeaderRole; primary vtable 0x5C7730 at
   +0x00, the ISettlerRole vtable 0x5C7718 at +0x30; the five own slots of 0x5C7718 are 0x45D370, 0x45D3A0, 0x45D4C0,
   0x45D4F0, 0x45D520). The constructor 0x45D170 calls the soldier's constructor 0x45B200, so the class derives from
   CSoldierRole. Only the overrides rebuilt here are declared; the others are the soldier's (see CSquadLeaderRole.cpp). */
#ifndef S4R_CSQUADLEADERROLE_HPP
#define S4R_CSQUADLEADERROLE_HPP

#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"

/* CSquadLeaderRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CSquadLeaderRole : public CSoldierRole {
public:
    /* 0x45D170 (thiscall, no arguments; ret 0; returns this): the constructor. Calls the soldier's constructor 0x45B200,
       then stores the vtable 0x5C7730 at +0, the vtable 0x5C7718 at +0x30 and zeroes the dwords +0x64, +0x68, +0x6C. */
    CSquadLeaderRole *Construct();

    /* 0x44E500 (thiscall, no arguments; ret 0): virtual slot 0 of the primary vtable, the role's type id (the global at
       0x62C038); overrides CSoldierRole::TypeId */
    int TypeId();

    /* 0x44E480 (thiscall, no arguments; ret 0): virtual slot 18 of the primary vtable, the squad leader's kind number
       (0x17, the SQUAD_LEADER role id of RoleCatalog.hpp); overrides CSoldierRole::Kind */
    game::roles::SettlerRoleId Kind();

    /* 0x44E4F0 (thiscall, no arguments; ret 0): virtual slot 33 of the primary vtable; returns false (a flag the
       squad leader does not set; its meaning is not known, the name is after the result) */
    bool Flag();

    /* 0x45D1A0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Calls the soldier's
       loader 0x45B350 first, then stores the vtables 0x5C7730 at +0 and 0x5C7718 at +0x30, reads the version (unsigned; only
       2 is accepted, else the settler exception), then the unsigned +0x64, the ints +0x68 and +0x6C, and the dword +0x70 = -1. */
    CSquadLeaderRole &Load(msvc6::IStream &stream);

    /* 0x44E510 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. It calls
       DestructorBody, then frees the object only when bit 0 of the flags is set. */
    CSquadLeaderRole *ScalarDeleting(unsigned flags);

    /* 0x44E530 (thiscall, no arguments; ret 0): the body of the scalar deleting destructor. It stores the vtables 0x5C7730 at +0 and
       0x5C7718 at +0x30, then tail-jumps to the soldier's destructor body 0x45B2D0 (called by address). */
    void DestructorBody();

    /* the squad leader's fields after the soldier's (meanings not known) */
    uint32_t field64;   /* +0x64 */
    int32_t  field68;   /* +0x68 */
    int32_t  field6C;   /* +0x6C */
    int32_t  field70;   /* +0x70: set to -1 by the loader */
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSquadLeaderRole *CC_THISCALL S4R_CSquadLeaderRole_Construct(game::roles::settlers::CSquadLeaderRole *self);
int CC_THISCALL S4R_CSquadLeaderRole_TypeId(game::roles::settlers::CSquadLeaderRole *self);
int CC_THISCALL S4R_CSquadLeaderRole_Kind(game::roles::settlers::CSquadLeaderRole *self);
uint8_t CC_THISCALL S4R_CSquadLeaderRole_Flag(game::roles::settlers::CSquadLeaderRole *self);
void *CC_THISCALL S4R_CSquadLeaderRole_Load(game::roles::settlers::CSquadLeaderRole *self, void *stream);
game::roles::settlers::CSquadLeaderRole *CC_THISCALL S4R_CSquadLeaderRole_ScalarDeleting(game::roles::settlers::CSquadLeaderRole *self, unsigned flags); /* 0x44E510 */
void CC_THISCALL S4R_CSquadLeaderRole_DestructorBody(game::roles::settlers::CSquadLeaderRole *self); /* 0x44E530 */

#endif
