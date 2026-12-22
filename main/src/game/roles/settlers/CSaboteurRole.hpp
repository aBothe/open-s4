/* game/roles/settlers/CSaboteurRole.hpp - the saboteur's settler role (RTTI CSaboteurRole, vtables 0x5C7F68 and 0x5C7F80).
   The object's first part is the ISelectableSettlerRole subobject (vtable 0x5C7F80 at +0x00, shared slots with the
   vtable 0x5C7F68 that starts at +0x30, as the RTTI offset 48 says). Only the functions below are rebuilt; the rest of
   the vtable (the walk, the state machines, the save) is still the original code. The object size is not known. */
#ifndef S4R_CSABOTEURROLE_HPP
#define S4R_CSABOTEURROLE_HPP

#include "msvc6.h"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"

/* CSaboteurRole.cpp */

namespace game {
namespace roles {
namespace settlers {

/* The saboteur derives from the soldier (CSoldierRole, which derives from ISelectableSettlerRole): its constructor 0x452940
   calls the soldier's constructor 0x45B200 and its destructor body 0x4529A0 calls the soldier's destructor body 0x45B2D0. */
class CSaboteurRole : public CSoldierRole {
public:
    /* 0x452940 (thiscall, no arguments; ret 0; returns this): the constructor. Calls the soldier's constructor 0x45B200,
       then stores the vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30, and zeroes the dword +0x64. */
    CSaboteurRole *Construct();

    /* 0x452970 (thiscall, no arguments; ret 0): virtual slot 0 of the 0x5C7F80 part, the role's type id (the global at 0x62A004) */
    int TypeId();

    /* 0x452960 (thiscall, no arguments; ret 0): virtual slot 18 of the 0x5C7F80 part, the saboteur's kind number (0xA) */
    game::roles::SettlerRoleId Kind();

    /* 0x45CFF0 (one argument: the settler; ret 4; returns the walk): virtual slot 5 of the 0x5C7F80 part. The original does
       not use this: it takes the settler from the stack into ecx. Creates a walk of type 0 for the settler's kind
       (byte +0x20 >> 4) and returns it (no start of the walk, unlike CGeologistRole::CreateWalk). */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x452980 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the 0x5C7F80 part, the scalar
       deleting destructor. Runs the destructor body 0x4529A0 and frees the object when bit 0 of the flags is set. */
    CSaboteurRole *ScalarDeleting(unsigned flags);

    /* 0x452AC0 (thiscall, one argument: the settler; ret 4): virtual slot 11 of the 0x5C7F80 part, the start of a walk. Calls the
       walk start 0x45B7D0 (the soldier code shared with CShamanRole::BeginWalk; called by address with this as the role, as the
       original does), then zeroes the dword +0x64. The name BeginWalk is a guess from the callee. */
    void BeginWalk(game::simulation::ObjectBase *settler);

    /* 0x4529A0 (thiscall, no arguments; ret 0): the destructor body; stores the vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30,
       then the original destructor body 0x45B2D0 (called, not jumped to; see the .cpp) */
    void ResetVtable();

    /* 0x4529C0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Calls the soldier's
       loader 0x45B350 first, then stores the vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30; the version (unsigned) 2 zeroes
       the dword +0x64, 3 reads it (unsigned); any other version throws the settler exception. */
    CSaboteurRole &Load(msvc6::IStream &stream);

    uint32_t field64;   /* +0x64: zeroed by the constructor and BeginWalk, read by the loader (meaning not known) */
};

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CSaboteurRole *CC_THISCALL S4R_CSaboteurRole_Construct(game::roles::settlers::CSaboteurRole *self);
int CC_THISCALL S4R_CSaboteurRole_TypeId(game::roles::settlers::CSaboteurRole *self);
int CC_THISCALL S4R_CSaboteurRole_Kind(game::roles::settlers::CSaboteurRole *self);
game::movement::CWalking *CC_THISCALL S4R_CSaboteurRole_CreateWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler);
game::roles::settlers::CSaboteurRole *CC_THISCALL S4R_CSaboteurRole_ScalarDeleting(game::roles::settlers::CSaboteurRole *self, unsigned flags);
void CC_THISCALL S4R_CSaboteurRole_BeginWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CSaboteurRole_ResetVtable(game::roles::settlers::CSaboteurRole *self);
void *CC_THISCALL S4R_CSaboteurRole_Load(game::roles::settlers::CSaboteurRole *self, void *stream);

#endif
