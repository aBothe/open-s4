/**
 * @file CSquadLeaderRole.cpp
 * @brief CSquadLeaderRole (RTTI, vtable 0x5C7730; secondary 0x5C7718), derived from CSoldierRole
 * @details
 *   `src/game/roles/settlers/CSquadLeaderRole.cpp` (with `CSquadLeaderRole.hpp`)
 *   Construct (0x45D170: CSoldierRole::Construct, the two vtables, the dwords +0x64, +0x68, +0x6C cleared; hooked). Load (0x45D1A0: CSoldierRole::Load 0x45B350 first, the two vtables, the version (unsigned) must be 2 (else ThrowSettlerLoadError), then the unsigned +0x64, the ints +0x68 and +0x6C, and the dword +0x70 = -1; hooked). Original: the rest (see the .cpp header). Checked: checkrets 2164 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the file probes. The Load thunk did not run in that save (the log does not show a squad leader), so it is verified by the stack check and by reading only. Earlier seed traces (2131 hooks) were identical with the Construct hook on and off for romans1, vikings1, mayans1 (6/6 each).
 */

/* CSquadLeaderRole.cpp - CSquadLeaderRole (CSquadLeaderRole.hpp): 0x45D170 (Construct), 0x44E500 (TypeId), 0x44E480 (Kind), 0x44E4F0 (Flag),
   0x45D310 (BeginWalk), 0x45D340 (UpdateField70), 0x45D370 (MixinInit, secondary slot 0), 0x45D520 (MixinSlot4, secondary slot 4).
   Not rebuilt yet (original code): the constructor body 0x45D1A0 (exception frame and a stream read), the secondary-subobject functions 0x45D3A0,
   0x45D4C0 and 0x45D4F0 (they call 0x45D530 and 0x45CD90 / 0x45CFB0), the override 0x45D250, and the other secondary slots. The other slots are
   the soldier's functions (CSoldierRole.cpp). */
#include "s4.h"
#include "game/EntityConstants.hpp"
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
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C7730);
    field64 = 0;
    field68 = 0;
    field6C = 0;
    mixin.vtable = (void *)0x005C7718;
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
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C7730);
    mixin.vtable = (void *)0x005C7718;

    unsigned version = 0;
    stream >> &version;
    if (version != 2)
        game::roles::ThrowSettlerLoadError();

    stream >> reinterpret_cast<unsigned *>(&field64);
    stream >> &field68;
    stream >> &field6C;
    field70 = -1;
    return *this;
}

/* the walk start of the soldier code (hooked as CShamanRole::BeginWalk), called by its address with this as the role */
#define ORIG_45B7D0 ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B7D0)
/* the soldier's shared function that 0x45D340 calls first (thiscall, one argument, ret 4; called by address) */
#define ORIG_45B8C0 ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B8C0)

/* 0x45D310 (thiscall, one argument: the settler; ret 4). Steps, as the original: the walk start 0x45B7D0 with the settler (ecx is
   still this), then +0x70 = -1 and +0x64, +0x68, +0x6C = 0. */
void CSquadLeaderRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    ORIG_45B7D0(this, settler);
    field70 = -1;
    field64 = 0;
    field68 = 0;
    field6C = 0;
}

/* 0x45D340 (thiscall, one argument: the settler; ret 4). Steps, as the original:
   1. 0x45B8C0 with the settler (by address, ecx is still this).
   2. Unless the mixin's byte +0x38 (its mode, the byte at +0x08 of the mixin) is 0 while +0x70 is above 0, +0x70 gets the settler's
      position dword (+0x18, x low word, y high word). */
void CSquadLeaderRole::UpdateField70(game::simulation::ObjectBase *settler)
{
    ORIG_45B8C0(this, settler);
    if (mixin.mode == 0 && field70 > 0)
        return;
    field70 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(&settler->pos));
}

/* 0x45D370 (on the mixin, three arguments: the object, the target, the flags; ret 0xC). Steps, as the original:
   1. The mixin's Init (0x47B350, rebuilt as CWarriorBehavior::Init) with the three arguments.
   2. The squad leader's +0x64, +0x68, +0x6C = 0 (the mixin's +0x34, +0x38, +0x3C).
   3. +0x70 = the object's position dword (+0x18), read after the Init call. */
void game::roles::settlers::CSquadLeaderRole::MixinInit(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *obj, int target, unsigned flags)
{
    sub->Init(obj, target, flags);
    CSquadLeaderRole *owner = static_cast<CSquadLeaderRole *>(CSoldierRole::PrimaryOfSecondary(sub));
    owner->field64 = 0;
    owner->field68 = 0;
    owner->field6C = 0;
    owner->field70 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(&obj->pos));
}

/* 0x45D520 (on the mixin, one argument: the settler; ret 4): the soldier's secondary slot 4 (0x45CF80) with the same mixin. */
void game::roles::settlers::CSquadLeaderRole::MixinSlot4(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    CSoldierRole::SecondarySlot4(sub, settler);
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

/* 0x44E510 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The object is
   freed only when bit 0 of the flags is set. */
game::roles::settlers::CSquadLeaderRole *game::roles::settlers::CSquadLeaderRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x44E530 (thiscall, no arguments; ret 0): the stores of the squad leader's destructor (0x5C7730 at +0, 0x5C7718 at +0x30), then
   the soldier's destructor body 0x45B2D0, called by address (the original's tail jump). */
void game::roles::settlers::CSquadLeaderRole::DestructorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C7730);
    mixin.vtable = (void *)0x005C7718;
    ((void (CC_THISCALL *)(void *))0x0045B2D0)(this);
}

CC_THISCALL game::roles::settlers::CSquadLeaderRole *S4R_CSquadLeaderRole_ScalarDeleting(game::roles::settlers::CSquadLeaderRole *self, unsigned flags)
{
    game::roles::settlers::CSquadLeaderRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CSquadLeaderRole_DestructorBody(game::roles::settlers::CSquadLeaderRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSquadLeaderRole_BeginWalk(game::roles::settlers::CSquadLeaderRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSquadLeaderRole_UpdateField70(game::roles::settlers::CSquadLeaderRole *self, game::simulation::ObjectBase *settler)
{
    self->UpdateField70(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSquadLeaderRole_MixinInit(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *obj, int target, unsigned flags)
{
    game::roles::settlers::CSquadLeaderRole::MixinInit(self, obj, target, flags);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSquadLeaderRole_MixinSlot4(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler)
{
    game::roles::settlers::CSquadLeaderRole::MixinSlot4(self, settler);
    S4R_NO_TAIL_JUMP();
}
