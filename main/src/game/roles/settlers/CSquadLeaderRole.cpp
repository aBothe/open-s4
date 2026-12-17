/**
 * @file CSquadLeaderRole.cpp
 * @brief CSquadLeaderRole (RTTI, vtable 0x5C7730; secondary 0x5C7718), derived from CSoldierRole
 * @details
 *   `src/game/roles/settlers/CSquadLeaderRole.cpp` (with `CSquadLeaderRole.hpp`)
 *   Construct (0x45D170: CSoldierRole::Construct, the two vtables, the dwords +0x64, +0x68, +0x6C cleared; hooked). Load (0x45D1A0: CSoldierRole::Load 0x45B350 first, the two vtables, the version (unsigned) must be 2 (else ThrowSettlerLoadError), then the unsigned +0x64, the ints +0x68 and +0x6C, and the dword +0x70 = -1; hooked). Original: the rest (see the .cpp header). Checked: checkrets 2164 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the file probes. The Load thunk did not run in that save (the log does not show a squad leader), so it is verified by the stack check and by reading only. Earlier seed traces (2131 hooks) were identical with the Construct hook on and off for romans1, vikings1, mayans1 (6/6 each).
 */

/* CSquadLeaderRole.cpp - CSquadLeaderRole (CSquadLeaderRole.hpp): 0x45D170 (Construct), 0x44E500 (TypeId), 0x44E480 (Kind), 0x44E4F0 (Flag).
   Not rebuilt yet (original code): the constructor body 0x45D1A0 (exception frame and a stream read), the secondary-subobject functions 0x45D370, 0x45D3A0, 0x45D4C0,
   0x45D4F0, 0x45D520, the scalar deleting destructor 0x44E510 (which calls 0x44E530 and frees the object when bit 1 of
   its argument is set) and the overrides 0x45D250, 0x45D340, 0x45D310 (they call the soldier's 0x45B590, 0x45B8C0,
   0x45B7D0). The other slots are the soldier's functions (CSoldierRole.cpp). */
#include "s4.h"
#include "game/roles/settlers/CSquadLeaderRole.hpp"

/* the squad leader's type id (slot 0, 0x44E500 reads it) */
#define SQUAD_LEADER_TYPE_ID  GAME_VAR(int, 0x0062C038)
/* the squad leader's kind number (slot 18, 0x44E480): the SQUAD_LEADER role id (0x17) */

namespace game {
namespace roles {
namespace settlers {

/* 0x45D170 (thiscall, no arguments; ret 0; returns this) */
CSquadLeaderRole *CSquadLeaderRole::Construct()
{
    CSoldierRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    *(void **)s = (void *)0x005C7730;
    *(uint32_t *)(s + 0x64) = 0;
    *(uint32_t *)(s + 0x68) = 0;
    *(uint32_t *)(s + 0x6C) = 0;
    *(void **)(s + 0x30) = (void *)0x005C7718;
    return this;
}

/* 0x45D1A0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Steps, as the original:
   1. The soldier's loader CSoldierRole::Load (0x45B350) first.
   2. The vtables 0x5C7730 at +0 and 0x5C7718 at +0x30.
   3. The version (unsigned): only 2 is accepted, else the settler exception (ThrowSettlerLoadError).
   4. The unsigned +0x64, the ints +0x68 and +0x6C from the stream, and the dword +0x70 = -1. */
CSquadLeaderRole &CSquadLeaderRole::Load(msvc6::IStream &stream)
{
    CSoldierRole::Load(stream);
    char *s = reinterpret_cast<char *>(this);
    *(void **)s = (void *)0x005C7730;
    *(void **)(s + 0x30) = (void *)0x005C7718;

    unsigned version = 0;
    stream >> &version;
    if (version != 2)
        game::roles::ThrowSettlerLoadError();

    stream >> reinterpret_cast<unsigned *>(s + 0x64);
    stream >> reinterpret_cast<int *>(s + 0x68);
    stream >> reinterpret_cast<int *>(s + 0x6C);
    *(int32_t *)(s + 0x70) = -1;
    return *this;
}

/* 0x44E500 (thiscall, no arguments; ret 0) */
int CSquadLeaderRole::TypeId()
{
    return SQUAD_LEADER_TYPE_ID;
}

/* 0x44E480 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CSquadLeaderRole::Kind()
{
    return game::roles::SettlerRoleId::SQUAD_LEADER;
}

/* 0x44E4F0 (thiscall, no arguments; ret 0): returns false */
bool CSquadLeaderRole::Flag()
{
    return false;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::settlers::CSquadLeaderRole *S4R_CSquadLeaderRole_Construct(game::roles::settlers::CSquadLeaderRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CSquadLeaderRole_TypeId(game::roles::settlers::CSquadLeaderRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSquadLeaderRole_Kind(game::roles::settlers::CSquadLeaderRole *self)
{
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSquadLeaderRole_Flag(game::roles::settlers::CSquadLeaderRole *self)
{
    auto result = self->Flag() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return (uint8_t)result;
}

/* hook entry: 0x45D1A0 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CSquadLeaderRole_Load(game::roles::settlers::CSquadLeaderRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}
