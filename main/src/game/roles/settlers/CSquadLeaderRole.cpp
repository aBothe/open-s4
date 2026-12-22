/**
 * @file CSquadLeaderRole.cpp
 * @brief CSquadLeaderRole (RTTI, vtable 0x5C7730; secondary 0x5C7718), derived from CSoldierRole
 * @details
 *   `src/game/roles/settlers/CSquadLeaderRole.cpp` (with `CSquadLeaderRole.hpp`)
 *   Construct (0x45D170: CSoldierRole::Construct, the two vtables, the dwords +0x64, +0x68, +0x6C cleared; hooked). Load (0x45D1A0: CSoldierRole::Load 0x45B350 first, the two vtables, the version (unsigned) must be 2 (else ThrowSettlerLoadError), then the unsigned +0x64, the ints +0x68 and +0x6C, and the dword +0x70 = -1; hooked). Original: the rest (see the .cpp header). Checked: checkrets 2164 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the file probes. The Load thunk did not run in that save (the log does not show a squad leader), so it is verified by the stack check and by reading only. Earlier seed traces (2131 hooks) were identical with the Construct hook on and off for romans1, vikings1, mayans1 (6/6 each).
 */

/* CSquadLeaderRole.cpp - CSquadLeaderRole (CSquadLeaderRole.hpp): 0x45D170 (Construct), 0x44E500 (TypeId), 0x44E480 (Kind), 0x44E4F0 (Flag),
   0x45D310 (BeginWalk), 0x45D340 (UpdateField70), 0x45D370 (MixinInit, secondary slot 0), 0x45D520 (MixinSlot4, secondary slot 4).
   0x45D3A0 (MixinSlot1, slot 1), 0x45D4C0 (MixinSlot2, slot 2) and 0x45D4F0 (MixinSlot3, slot 3) are rebuilt too, and so is
   0x45D250 (Dump, slot 1).
   Not rebuilt yet (original code): the constructor body 0x45D1A0 (exception frame and a stream read), 0x45D530 (called by address),
   and the other secondary slots. The other slots are the soldier's functions (CSoldierRole.cpp). */
#include "s4.h"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/HexDistance.hpp"
#include "msvc6_stream.h"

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

/* 0x45D250 (slot 1, thiscall, one argument: the stream; ret 4). Steps, as the original: 1. the soldier's dump 0x45B590
   (CSoldierRole::Dump, called directly); 2. ' ', 2 (unsigned), ' '; 3. ' ', field64 (unsigned), ' '; 4. ' ', field68 (int), ' ';
   5. ' ', field6C (int), ' '. */
void CSquadLeaderRole::Dump(msvc6::OStream &stream)
{
    CSoldierRole::Dump(stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << field64 << ' ';
    stream << ' ' << field68 << ' ';
    stream << ' ' << field6C << ' ';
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
/* the soldier's shared function that 0x45D340 calls first (thiscall, one argument, ret 4; called by address) */
#define ORIG_45B8C0 ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B8C0)

/* 0x45D310 (thiscall, one argument: the settler; ret 4). Steps, as the original: the walk start 0x45B7D0 with the settler (ecx is
   still this), then +0x70 = -1 and +0x64, +0x68, +0x6C = 0. */
void CSquadLeaderRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    reinterpret_cast<CShamanRole *>(this)->BeginWalk(settler);    /* 0x45B7D0, shared code */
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

/* the owner's shared follow-up of the secondary slots 1 and 3 (thiscall on the primary object, one argument: the settler; ret 4; not
   rebuilt; the result is not used by the callers) */
#define ORIG_45D530(owner, s)  ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045D530)(owner, s)
/* the soldier's secondary slot 3 (thiscall on the mixin, three arguments; ret 0xC; returns eax; not rebuilt) */
#define ORIG_45CD90(sub, s, a, b)  ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t, uint32_t))0x0045CD90)(sub, s, a, b)

/* 0x45D3A0 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. r = the soldier's secondary slot 1 (0x45CD60, rebuilt as CSoldierRole::SecondarySlot1) with the settler; the full eax is kept.
   2. The body runs only when r & 0x10, the word at the object's +0x2C has 0xF000 bits, and the settler's flags have 0x2000.
   3. When field70 (the object's +0x70, the mixin's +0x40) is not above 0 (signed), field70 = the settler's position dword.
   4. Otherwise the cell distance d = HexDistance(dx, dy) between field70 and the settler's position (x = low word, unsigned; y = high word,
      signed; dx = fx - sx, dy = fy - sy). When d is below 3 (signed), nothing more happens.
   5. The grid word at (fy * W + fx) and (sy * W + sx), W = the dword at 0x6829A8, from the array at 0x681DFC, gives two ids; the records
      of 20 bytes at 0x9040FC + 20 * id have their low words compared. When they differ, field70 = the settler's position.
      When they are equal, the settler's walker (+0x54) gets its virtual slot 2 with field70 and (mixin flags & 0x1060) | 0x2000.
   6. 0x45D530 on the primary object with the settler, then return r. */
uint32_t CSquadLeaderRole::MixinSlot1(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t r = CSoldierRole::SecondarySlot1(sub, settler);
    CSquadLeaderRole *owner = static_cast<CSquadLeaderRole *>(CSoldierRole::PrimaryOfSecondary(sub));
    const uint32_t settlerFlags = static_cast<uint32_t>(settler->flags);
    if ((r & 0x10u) != 0 && (owner->word2C & 0xF000u) != 0 && (settlerFlags & 0x2000u) != 0) {
        const uint32_t settlerPos = *reinterpret_cast<const uint32_t *>(&settler->pos);
        if (owner->field70 <= 0) {
            owner->field70 = static_cast<int32_t>(settlerPos);
        } else {
            const uint32_t fieldPos = static_cast<uint32_t>(owner->field70);
            const int32_t fx = static_cast<int32_t>(fieldPos & 0xFFFFu);
            const int32_t fy = static_cast<int32_t>(fieldPos) >> 16;
            const int32_t sx = static_cast<int32_t>(settlerPos & 0xFFFFu);
            const int32_t sy = static_cast<int32_t>(settlerPos) >> 16;
            const int dist = game::map::HexDistance(fx - sx, fy - sy);
            if (dist >= 3) {
                const int32_t width = GAME_VAR(int32_t, 0x006829A8);
                const uint16_t *grid = GAME_VAR(uint16_t *, 0x00681DFC);
                const uint32_t *records = reinterpret_cast<const uint32_t *>(0x009040FC);
                const uint32_t idField = grid[fy * width + fx];
                const uint32_t idSettler = grid[sy * width + sx];
                const uint32_t keyField = records[idField * 5];
                const uint32_t keySettler = records[idSettler * 5];
                if (((keyField ^ keySettler) & 0xFFFFu) != 0) {
                    owner->field70 = static_cast<int32_t>(settlerPos);
                } else {
                    game::movement::CWalking *walker = static_cast<game::simulation::MovingEntity *>(settler)->walker;
                    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(walker, 2))(walker, fieldPos,
                                                                                         (sub->flags & 0x1060u) | 0x2000u);
                }
            }
        }
    }
    ORIG_45D530(owner, settler);
    return r;
}

/* 0x45D4C0 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original: the soldier's secondary slot 2
   (0x45CFB0, rebuilt as CSoldierRole::SecondarySlot2) with the settler; r is its result; then 0x45D530 on the primary object with the
   settler; returns r. */
uint32_t CSquadLeaderRole::MixinSlot2(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t r = CSoldierRole::SecondarySlot2(sub, settler);
    ORIG_45D530(CSoldierRole::PrimaryOfSecondary(sub), settler);
    return r;
}

/* 0x45D4F0 (on the mixin, three arguments: the settler and two more; ret 0xC; returns eax). Steps, as the original: 0x45D530 on the
   primary object with the settler, then the soldier's secondary slot 3 (0x45CD90) on the mixin with the settler and the two arguments;
   its eax is returned. */
uint32_t CSquadLeaderRole::MixinSlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t a2, uint32_t a3)
{
    ORIG_45D530(CSoldierRole::PrimaryOfSecondary(sub), settler);
    return ORIG_45CD90(sub, settler, a2, a3);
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

/* hook entry: 0x45D250 (thiscall, one argument: the stream; ret 4) */
void CC_THISCALL S4R_CSquadLeaderRole_Dump(game::roles::settlers::CSquadLeaderRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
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

CC_THISCALL uint32_t S4R_CSquadLeaderRole_MixinSlot1(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler)
{
    uint32_t result = game::roles::settlers::CSquadLeaderRole::MixinSlot1(self, settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSquadLeaderRole_MixinSlot2(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler)
{
    uint32_t result = game::roles::settlers::CSquadLeaderRole::MixinSlot2(self, settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSquadLeaderRole_MixinSlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t a2, uint32_t a3)
{
    uint32_t result = game::roles::settlers::CSquadLeaderRole::MixinSlot3(self, settler, a2, a3);
    S4R_NO_TAIL_JUMP();
    return result;
}
