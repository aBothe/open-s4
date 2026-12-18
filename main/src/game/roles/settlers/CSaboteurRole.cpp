/**
 * @file CSaboteurRole.cpp
 * @brief CSaboteurRole (RTTI, vtable 0x5C7F80; secondary 0x5C7F68), derived from CSoldierRole
 * @details
 *   `src/game/roles/settlers/CSaboteurRole.cpp` (with `CSaboteurRole.hpp`)
 *   Construct (0x452940: CSoldierRole::Construct, the two vtables, the dword +0x64 cleared; hooked). Load (0x4529C0: CSoldierRole::Load 0x45B350 first, the two vtables, the version (unsigned): 2 zeroes +0x64, 3 reads it, else ThrowSettlerLoadError; hooked). Original: the state functions and slots 0 to 38 (listed in the .cpp). Checked: checkrets 2164 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the file probes. The Load thunk did not run in that save (the log does not show a saboteur), so it is verified by the stack check and by reading only. Earlier seed traces (2131 hooks) were identical with the Construct hook on and off for romans1, vikings1, mayans1 (6/6 each).
 */

/* CSaboteurRole.cpp - CSaboteurRole (CSaboteurRole.hpp): 0x452940 (Construct), 0x452970 (TypeId), 0x452960 (Kind), 0x45CFF0 (CreateWalk),
   0x452980 (ScalarDeleting), 0x4529A0 (ResetVtable).
   0x452AC0 (BeginWalk, slot 11) is rebuilt too.
   Not rebuilt (original code): the vtable 0x5C7F68 slots 0 to 5 (0x47B350, 0x45CD60, 0x45CFB0, 0x452BB0, 0x45CF80, 0x606C40),
   the state functions (0x45B710, 0x45B8C0, 0x45BE40, 0x45C550, 0x45C1E0, 0x45C600, 0x45D010, 0x45D050,
   0x45D060), 0x452A60, 0x452AE0 and the walk / save functions of slots 6 to 38. */
#include "s4.h"
#include "game/roles/settlers/CSaboteurRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

/* the vtable of the ISelectableSettlerRole part of CSaboteurRole, stored by the destructor body 0x4529A0 */
#define SABOTEUR_VTABLE       0x005C7F80   /* the interface part at +0 */
#define SABOTEUR_OWN_VTABLE   0x005C7F68   /* the saboteur's own vtable at +0x30 */
#define SABOTEUR_TYPE_ID      GAME_VAR(int, 0x0062A004)  /* the role's type id (slot 0), the global read by 0x452970 */
#define SABOTEUR_WALK_TYPE    0                           /* the walk type passed to CWalking::Create (the first argument) */

/* the destructor body that the saboteur's destructor tail-jumps to (ret 0, thiscall) */
#define ORIG_45B2D0  ((void (CC_THISCALL *)(void *))0x0045B2D0)

/* the macro of the hook thunks: the thunk keeps its own ret N (no tail jump, see CGeologistRole.cpp) */

namespace game {
namespace roles {
namespace settlers {

/* 0x452940 (thiscall, no arguments; ret 0; returns this) */
CSaboteurRole *CSaboteurRole::Construct()
{
    CSoldierRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    *(void **)s = (void *)SABOTEUR_VTABLE;
    *(void **)(s + 0x30) = (void *)SABOTEUR_OWN_VTABLE;
    *(uint32_t *)(s + 0x64) = 0;
    return this;
}

/* 0x4529C0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Steps, as the original:
   1. The soldier's loader CSoldierRole::Load (0x45B350) first.
   2. The vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30.
   3. The version (unsigned): 2 zeroes the dword +0x64; 3 reads it (unsigned); any other version throws the settler exception. */
CSaboteurRole &CSaboteurRole::Load(msvc6::IStream &stream)
{
    CSoldierRole::Load(stream);
    char *s = reinterpret_cast<char *>(this);
    *(void **)s = (void *)SABOTEUR_VTABLE;
    *(void **)(s + 0x30) = (void *)SABOTEUR_OWN_VTABLE;

    unsigned version = 0;
    stream >> &version;
    if (version == 2)
        *(uint32_t *)(s + 0x64) = 0;
    else if (version == 3)
        stream >> reinterpret_cast<unsigned *>(s + 0x64);
    else
        game::roles::ThrowSettlerLoadError();
    return *this;
}

/* 0x452970 (thiscall, no arguments; ret 0) */
int CSaboteurRole::TypeId()
{
    return SABOTEUR_TYPE_ID;
}

/* 0x452960 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CSaboteurRole::Kind()
{
    return game::roles::SettlerRoleId::SABOTEUR;
}

/* 0x45CFF0 (one argument: the settler; ret 4). The original takes the settler from the stack into ecx, so the role
   object (ecx on entry) is not used. The walk is created as CGeologistRole::CreateWalk creates its walk, without the
   start call. The original function at 0x45CFF0 is shared with CShamanRole (the same code, walk type 0), and that
   class's thunk is the one hooked: S4R_CSaboteurRole_CreateWalk is not in kHooks. */
game::movement::CWalking *CSaboteurRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    return game::movement::CWalking::Create(SABOTEUR_WALK_TYPE, kind);
}

/* 0x452980 (thiscall, one argument: the flags; ret 4; returns this) */
CSaboteurRole *CSaboteurRole::ScalarDeleting(unsigned flags)
{
    ResetVtable();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the walk start of the soldier code, shared with CShamanRole::BeginWalk (0x45B7D0, thiscall, one argument; ret 4). Called by
   address with this as the role, as the original calls it: the hook thunk of that address runs the shared code. */
#define ORIG_45B7D0 ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B7D0)

/* 0x452AC0 (thiscall, one argument: the settler; ret 4): virtual slot 11. Calls the walk start 0x45B7D0 with the settler (ecx is
   still the role), then zeroes the dword +0x64 */
void CSaboteurRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    ORIG_45B7D0(this, settler);
    *reinterpret_cast<uint32_t *>(reinterpret_cast<char *>(this) + 0x64) = 0;
}

/* 0x4529A0 (thiscall, no arguments; ret 0): stores the vtable 0x5C7F80 at +0 and 0x5C7F68 at +0x30, then the original
   tail-jumps to 0x45B2D0 (the destructor body that the soldier shares; it stores the soldier vtables 0x5C967C / 0x5C9664
   and frees the list at +0x58). The rebuild calls it and returns, so the thunk keeps its own ret 0.
   Uncertain (see the report): the saboteur's destructor ends in the soldier's destructor body; kept as the original does. */
void CSaboteurRole::ResetVtable()
{
    *reinterpret_cast<uint32_t *>(this) = SABOTEUR_VTABLE;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<char *>(this) + 0x30) = SABOTEUR_OWN_VTABLE;
    ORIG_45B2D0(this);
    S4R_NO_TAIL_JUMP();
}

}
}
}

CC_THISCALL game::roles::settlers::CSaboteurRole *S4R_CSaboteurRole_Construct(game::roles::settlers::CSaboteurRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CSaboteurRole_TypeId(game::roles::settlers::CSaboteurRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSaboteurRole_Kind(game::roles::settlers::CSaboteurRole *self)
{
    int result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::movement::CWalking *S4R_CSaboteurRole_CreateWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CSaboteurRole *S4R_CSaboteurRole_ScalarDeleting(game::roles::settlers::CSaboteurRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSaboteurRole_BeginWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSaboteurRole_ResetVtable(game::roles::settlers::CSaboteurRole *self)
{
    self->ResetVtable();
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x4529C0 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CSaboteurRole_Load(game::roles::settlers::CSaboteurRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}
