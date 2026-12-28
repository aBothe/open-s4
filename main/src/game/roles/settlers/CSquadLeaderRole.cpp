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
   Not rebuilt yet (original code): the constructor body 0x45D1A0 (exception frame and a stream read),
   and the other secondary slots. The other slots are the soldier's functions (CSoldierRole.cpp). */
#include "engine/ExeImage.hpp"
#include "game/RttiTypes.hpp"
#include "msvc6_runtime.hpp"
#include "UnwindGuard.hpp"
#include "game/map/TileRecord.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "s4.h"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/HexDistance.hpp"
#include "msvc6_stream.h"
#include "game/map/Landscape.hpp"
#include "game/CGroupMgr.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"
#include "game/simulation/CObjectList.hpp"

/* the squad leader's type id (slot 0, 0x44E500 reads it) */
/* the squad leader's kind number (slot 18, 0x44E480): the SQUAD_LEADER role id (0x17) */

namespace game {
namespace roles {
namespace settlers {

/* 0x45D170 (thiscall, no arguments; ret 0; returns this) */
CSquadLeaderRole *CSquadLeaderRole::Construct()
{
    CSoldierRole::Construct();
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C7730));
    nextSpreadTick = 0;
    field68 = 0;
    spreadDestination = 0;
    mixin.vtable = (void *)EXE_ADDRESS(0x005C7718);
    return this;
}

/* 0x45D250 (slot 1, thiscall, one argument: the stream; ret 4). Steps, as the original: 1. the soldier's dump 0x45B590
   (CSoldierRole::Dump, called directly); 2. ' ', 2 (unsigned), ' '; 3. ' ', nextSpreadTick (unsigned), ' '; 4. ' ', field68 (int), ' ';
   5. ' ', spreadDestination (int), ' '. */
void CSquadLeaderRole::Dump(msvc6::OStream &stream)
{
    CSoldierRole::Dump(stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << nextSpreadTick << ' ';
    stream << ' ' << field68 << ' ';
    stream << ' ' << spreadDestination << ' ';
}

/* 0x45D1A0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Steps, as the original:
   1. The soldier's loader CSoldierRole::Load (0x45B350) first.
   2. The vtables 0x5C7730 at +0 and 0x5C7718 at +0x30.
   3. The version (unsigned): only 2 is accepted, else the settler exception (ThrowSettlerLoadError).
   4. The unsigned +0x64, the ints +0x68 and +0x6C from the stream, and the dword +0x70 = -1. */
CSquadLeaderRole &CSquadLeaderRole::Load(msvc6::IStream &stream)
{
    CSoldierRole::Load(stream);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C7730));
    mixin.vtable = (void *)EXE_ADDRESS(0x005C7718);

    unsigned version = 0;
    stream >> &version;
    if (version != 2)
        game::roles::ThrowSettlerLoadError();

    stream >> reinterpret_cast<unsigned *>(&nextSpreadTick);
    stream >> &field68;
    stream >> &spreadDestination;
    recordedPosition = -1;
    return *this;
}

/* the walk start of the soldier code (hooked as CShamanRole::BeginWalk), called by its address with this as the role */
/* 0x45D310 (thiscall, one argument: the settler; ret 4). Steps, as the original: the walk start 0x45B7D0 with the settler (ecx is
   still this), then +0x70 = -1 and +0x64, +0x68, +0x6C = 0. */
void CSquadLeaderRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    reinterpret_cast<CShamanRole *>(this)->BeginWalk(settler);    /* 0x45B7D0, shared code */
    recordedPosition = -1;
    nextSpreadTick = 0;
    field68 = 0;
    spreadDestination = 0;
}

/* 0x45D340 (thiscall, one argument: the settler; ret 4). Steps, as the original:
   1. CSoldierRole::Slot7 (0x45B8C0) with the settler (ecx is still this).
   2. Unless the mixin's byte +0x38 (its mode, the byte at +0x08 of the mixin) is 0 while +0x70 is above 0, +0x70 gets the settler's
      position dword (+0x18, x low word, y high word). */
void CSquadLeaderRole::UpdateField70(game::simulation::ObjectBase *settler)
{
    CSoldierRole::Slot7(settler);
    if (mixin.mode == 0 && recordedPosition > 0)
        return;
    recordedPosition = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(&settler->pos));
}

/* 0x45D370 (on the mixin, three arguments: the object, the target, the flags; ret 0xC). Steps, as the original:
   1. The mixin's Init (0x47B350, rebuilt as CWarriorBehavior::Init) with the three arguments.
   2. The squad leader's +0x64, +0x68, +0x6C = 0 (the mixin's +0x34, +0x38, +0x3C).
   3. +0x70 = the object's position dword (+0x18), read after the Init call. */
void game::roles::settlers::CSquadLeaderRole::MixinInit(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *obj, int target, unsigned flags)
{
    sub->Init(obj, target, flags);
    CSquadLeaderRole *owner = static_cast<CSquadLeaderRole *>(CSoldierRole::PrimaryOfSecondary(sub));
    owner->nextSpreadTick = 0;
    owner->field68 = 0;
    owner->spreadDestination = 0;
    owner->recordedPosition = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(&obj->pos));
}

/* 0x45D520 (on the mixin, one argument: the settler; ret 4): the soldier's secondary slot 4 (0x45CF80) with the same mixin. */
void game::roles::settlers::CSquadLeaderRole::MixinSlot4(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    CSoldierRole::SecondarySlot4(sub, settler);
}

// Origin (inferred): compiler-generated from ordinary C++: fild, fsqrt, fmul/fadd on doubles, _ftol in 0x45D530
// Float to int: _ftol truncation
/* 0x45D530 (thiscall, one argument: the settler; ret 4; no result): see the header. Steps, as the original:
   1. Nothing while the game tick (+0x20 of the object at 0xA32A04) is below nextSpreadTick (unsigned).
   2. group = the high nibble of word2C; the group manager (pointer at 0x62C8DC) counts the members (slot 3, player and group). With group
      or count - 1 not above 0: spreadDestination = 0.
   3. radius = trunc(sqrt(count) * 0.75 + 3.0); the destination is the walker's slot 8 (negative: the settler's position).
   4. The cells around the destination are listed (CellList::Fill), one per other member (slot 30 of the settler gives its mixin).
      Unless spreadDestination was not above 0 (first time), a member is only sent when its target is farther than radius both from the
      settler and from the listed cell. The mixin's slot 0 gets (member, cell, walk flags).
   5. spreadDestination = the destination, nextSpreadTick = tick + 45. */
void CSquadLeaderRole::SpreadMembers(game::simulation::ObjectBase *settler)
{
    const uint32_t tick = static_cast<uint32_t>(game::CGameType::Running().tick);
    if (tick < nextSpreadTick)
        return;
    const uint32_t player = settler->Player();
    const uint32_t group = static_cast<uint32_t>(word2C) >> 12;
    if (static_cast<int32_t>(group) <= 0) {
        spreadDestination = 0;
        return;
    }
    CGroupMgr *const mgr = ::CGroupMgr::Current();
    const int32_t count = mgr->CallValueAt68(player, group);
    if (count <= 1) {
        spreadDestination = 0;
        return;
    }
    const uint32_t walkFlags = (mixin.flags & (1u << 21)) != 0 ? 0x200000u : 0x100000u;
    int32_t radius = 0;
    const uint32_t kFtol = EXE_ADDRESS(0x005B043E);
    __asm__ volatile("fildl %[n]\n\t"
                     "fsqrt\n\t"
                     "fmull %[k]\n\t"
                     "faddl %[b]\n\t"
                     "calll *%[ftol]\n\t"
                     "movl %%eax, %[r]\n\t"
                     : [r] "=m"(radius)
                     : [n] "m"(count), [k] "m"(game::roles::settlers::CSquadLeaderRole::SpreadScale()), [b] "m"(game::roles::settlers::CSquadLeaderRole::SpreadOffset()),
                       [ftol] "m"(kFtol)
                     : "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)", "memory");
    game::movement::CWalking *walker = static_cast<game::simulation::MovingEntity *>(settler)->walker;
    const bool firstTime = spreadDestination <= 0;
    int32_t dest = walker->CallPendingNextPos();
    if (dest < 0)
        dest = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(&settler->pos));
    CGroupMgr::CellList list;
    list.Fill(dest & 0xFFFF, dest >> 16, count, 0, static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(&settler->pos)));
    const uint32_t selfId = settler->id;
    const uint16_t *ids = reinterpret_cast<const uint16_t *>(mgr->CallAddressAt6C(player, group));
    for (int32_t k = 0; k < count; ++k) {
        const uint32_t id = ids[k];
        if (id == selfId)
            continue;
        game::simulation::ObjectBase *member = game::simulation::CObjectList::Instance()[id];
        if (member == nullptr || *(reinterpret_cast<const uint8_t *>(member) + 0x0A) != 1)
            member = nullptr;    /* then slot 30 is read from a null pointer, as the original does */
        game::roles::CWarriorBehavior *beh = ((game::roles::CWarriorBehavior *(CC_THISCALL *)(void *))VFUNC(member, 30))(member);
        if (beh == nullptr)
            continue;
        const uint32_t targetPosition = static_cast<uint32_t>(beh->target);
        const uint32_t cell = list.cells[list.index];
        list.index = list.index < list.count ? list.index + 1 : 0;
        if (!firstTime) {
            const int32_t px = static_cast<int32_t>(targetPosition & 0xFFFFu);
            const int32_t py = static_cast<int32_t>(targetPosition) >> 16;
            const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
            if (game::map::HexDistance(static_cast<int32_t>(pos & 0xFFFFu) - px, (static_cast<int32_t>(pos) >> 16) - py) <= radius)
                continue;
            if (game::map::HexDistance(static_cast<int32_t>(cell & 0xFFFFu) - px, (static_cast<int32_t>(cell) >> 16) - py) <= radius)
                continue;
        }
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t, uint32_t))VFUNC(beh, 0))(beh, member, cell, walkFlags);
    }
    spreadDestination = dest;
    nextSpreadTick = tick + 0x2D;
}

/* 0x45D3A0 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. goalValue = the soldier's secondary slot 1 (0x45CD60, rebuilt as CSoldierRole::SecondarySlot1) with the settler; the full eax is kept.
   2. The body runs only when r & 0x10, the word at the object's +0x2C has 0xF000 bits, and the settler's flags have 0x2000.
   3. When recordedPosition (the object's +0x70, the mixin's +0x40) is not above 0 (signed), recordedPosition = the settler's position dword.
   4. Otherwise the cell distance d = HexDistance(dx, dy) between recordedPosition and the settler's position (x = low word, unsigned; y = high word,
      signed; dx = fx - sx, dy = fy - sy). When d is below 3 (signed), nothing more happens.
   5. The grid word at (fy * W + fx) and (sy * W + sx), W = the dword at 0x6829A8, from the array at 0x681DFC, gives two ids; the records
      of 20 bytes at 0x9040FC + 20 * id have their low words compared. When they differ, recordedPosition = the settler's position.
      When they are equal, the settler's walker (+0x54) gets its virtual slot 2 with recordedPosition and (mixin flags & 0x1060) | 0x2000.
   6. 0x45D530 on the primary object with the settler, then return r. */
uint32_t CSquadLeaderRole::MixinSlot1(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t goalValue = CSoldierRole::SecondarySlot1(sub, settler);
    CSquadLeaderRole *owner = static_cast<CSquadLeaderRole *>(CSoldierRole::PrimaryOfSecondary(sub));
    if ((goalValue & 0x10u) != 0 && (owner->word2C & 0xF000u) != 0 && settler->HasFlag(game::simulation::ObjectFlags::SettlerGoal)) {
        const uint32_t settlerPos = *reinterpret_cast<const uint32_t *>(&settler->pos);
        if (owner->recordedPosition <= 0) {
            owner->recordedPosition = static_cast<int32_t>(settlerPos);
        } else {
            const uint32_t fieldPos = static_cast<uint32_t>(owner->recordedPosition);
            const int32_t fx = static_cast<int32_t>(fieldPos & 0xFFFFu);
            const int32_t fy = static_cast<int32_t>(fieldPos) >> 16;
            const int32_t sx = static_cast<int32_t>(settlerPos & 0xFFFFu);
            const int32_t sy = static_cast<int32_t>(settlerPos) >> 16;
            const int dist = game::map::HexDistance(fx - sx, fy - sy);
            if (dist >= 3) {
                const int32_t width = game::map::Landscape::Get().Size();
                const uint16_t *grid = game::map::Landscape::Get().TileIds();
                const uint32_t fieldTileId = grid[fy * width + fx];
                const uint32_t settlerTileId = grid[sy * width + sx];
                const game::map::TileRecord &fieldRecord = game::map::TileRecord::At(fieldTileId);
                const game::map::TileRecord &settlerRecord = game::map::TileRecord::At(settlerTileId);
                if (fieldRecord.Sector() != settlerRecord.Sector()) {
                    owner->recordedPosition = static_cast<int32_t>(settlerPos);
                } else {
                    game::movement::CWalking *walker = static_cast<game::simulation::MovingEntity *>(settler)->walker;
                    walker->CallSetPosition(static_cast<int>(fieldPos), static_cast<int>((sub->flags & 0x1060u) | 0x2000u));
                }
            }
        }
    }
    owner->SpreadMembers(settler);    /* 0x45D530 */
    return goalValue;
}

/* 0x45D4C0 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original: the soldier's secondary slot 2
   (0x45CFB0, rebuilt as CSoldierRole::SecondarySlot2) with the settler; r is its result; then 0x45D530 on the primary object with the
   settler; returns r. */
uint32_t CSquadLeaderRole::MixinSlot2(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t goalValue = CSoldierRole::SecondarySlot2(sub, settler);
    static_cast<CSquadLeaderRole *>(CSoldierRole::PrimaryOfSecondary(sub))->SpreadMembers(settler);    /* 0x45D530 */
    return goalValue;
}

/* 0x45D4F0 (on the mixin, three arguments: the settler and two more; ret 0xC; returns eax). Steps, as the original: 0x45D530 on the
   primary object with the settler, then the soldier's secondary slot 3 (0x45CD90) on the mixin with the settler and the two arguments;
   its eax is returned. */
uint32_t CSquadLeaderRole::MixinSlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode)
{
    static_cast<CSquadLeaderRole *>(CSoldierRole::PrimaryOfSecondary(sub))->SpreadMembers(settler);    /* 0x45D530 */
    return game::roles::settlers::CSoldierRole::SecondarySlot3(sub, settler, targetId, mode); /* 0x45CD90: the soldier's secondary slot 3 */
}

/* 0x44E500 (thiscall, no arguments; ret 0) */
int CSquadLeaderRole::TypeId()
{
    return CSquadLeaderRole::GlobalTypeId();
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
   the soldier's destructor body 0x45B2D0, called directly (the original's tail jump). */
void game::roles::settlers::CSquadLeaderRole::DestructorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C7730));
    mixin.vtable = (void *)EXE_ADDRESS(0x005C7718);
    CSoldierRole::DestructorBody();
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

CC_THISCALL uint32_t S4R_CSquadLeaderRole_MixinSlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode)
{
    uint32_t result = game::roles::settlers::CSquadLeaderRole::MixinSlot3(self, settler, targetId, mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x45D530 (thiscall, one argument: the settler; ret 4) */
void CC_THISCALL S4R_CSquadLeaderRole_SpreadMembers(game::roles::settlers::CSquadLeaderRole *self, game::simulation::ObjectBase *settler)
{
    self->SpreadMembers(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x4089C0 (cdecl, the stream; ret 0; returns the new object or null): the object reader of the squad leader. The original
   reads an unsigned long and drops it; a stream whose fail or bad bits (the byte at the virtual base displacement + 4,
   bits 2 and 4) are set throws the serial error (vtable 0x5C1F8C, throw info 0x60C8F8; as CPersistenceRegistry.cpp).
   Then a 0x74-byte block is allocated and CSquadLeaderRole::Load (0x45D1A0) reads the object into it. The block is
   released when the load throws, as the original's frame does; a null block gives null. */
namespace {
struct SerialErrorObject {
    const void *vtable;
};
}

void *CC_CDECL S4R_CSquadLeaderRole_ReadObject(msvc6::IStream *stream)
{
    msvc6::IStream &in = *stream;
    unsigned long discarded = 0;
    in >> &discarded;

    /* the stream's virtual base displacement: the vtable's second dword */
    const void *const vtbl = *reinterpret_cast<const void *const *>(stream);
    const int32_t disp = static_cast<const int32_t *>(vtbl)[1];
    const uint8_t state = reinterpret_cast<const uint8_t *>(stream)[disp + 4];
    if (state & 6) {
        SerialErrorObject exc;
        exc.vtable = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F8C));
        msvc6::CxxThrowException(&exc, reinterpret_cast<const void *>(EXE_ADDRESS(0x0060C8F8)));
    }

    void *const block = msvc6::OperatorNew(0x74);
    msvc6::UnwindGuard onThrow([&] { msvc6::OperatorDelete(block); });
    if (block != nullptr)
        static_cast<game::roles::settlers::CSquadLeaderRole *>(block)->Load(in);
    onThrow.Dismiss();
    return block;
}

/* 0x45D2E0 */
game::roles::settlers::CSquadLeaderRole *CC_CDECL game::roles::settlers::CSquadLeaderRole::ReadFromStream(msvc6::IStream &stream)
{
    return static_cast<CSquadLeaderRole *>(msvc6::RTDynamicCast(S4R_CSquadLeaderRole_ReadObject(&stream), 0,
                                                                RttiTypes::CPersistence(), RttiTypes::CSquadLeaderRole(), 1));
}

game::roles::settlers::CSquadLeaderRole *CC_CDECL S4R_CSquadLeaderRole_ReadFromStream(msvc6::IStream *stream)
{
    game::roles::settlers::CSquadLeaderRole *const role = game::roles::settlers::CSquadLeaderRole::ReadFromStream(*stream);
    S4R_NO_TAIL_JUMP();
    return role;
}
