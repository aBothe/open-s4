/**
 * @file CSoldierRole.cpp
 * @brief CSoldierRole (RTTI, vtables 0x5C967C primary, 0x5C9664 secondary), the base of CSaboteurRole and CSquadLeaderRole
 * @details
 *   `src/game/roles/settlers/CSoldierRole.cpp` (with `CSoldierRole.hpp`)
 *   Construct (0x45B200: calls ISelectableSettlerRole::Construct, the mixin Construct at +0x30, the list sentinel of 0x20 bytes at +0x58, the vtables, the byte +0x49 = the global `SOLDIER_FLAG_49` (0x731E18), the dwords +0x4C, +0x50, +0x60 cleared; hooked). Original: the EH cleanup frame, and the rest of the class (see the .cpp header). Byte +0x54 is stored as 0 (uninitialised in the original, BUGS.md row 138). Load (0x45B350: ISelectableSettlerRole::Load, the mixin Construct at +0x30 again, the byte +0x54 = the low byte of the stream argument, the list at +0x58 with the count at +0x5C, the vtables, the dword +0x50; the version (1 or 2, else ThrowSettlerLoadError); the int +0x3C, the unsigned +0x40 and the entity list read through ReadEntityObject and EntityTaskList::PushBack as in CThiefRole::Load; the tails differ: version 1 stores the global SOLDIER_FLAG_49 at +0x49 and 0 at +0x4C, version 2 reads both from the stream; hooked). Original: the EH cleanup frames, and the rest of the class (see the .cpp header). Checked: checkrets 2162 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the known file probes (0xE06D7363). No seed-trace comparison was run for Load, and the log does not show whether a soldier was in that save.
 */

/* CSoldierRole.cpp - CSoldierRole (CSoldierRole.hpp): 0x45B200 (Construct), 0x45B350 (Load), 0x45B2A0 (TypeId), 0x45B290 (Kind),
   and 0x45B590 (Dump, slot 1).
   Not rebuilt yet (original code): the destructor body 0x45B2D0 (called by address from the scalar deleting
   destructor 0x45B2B0, which is rebuilt), and the secondary-subobject function 0x47B350 (they
   run with this = object + 0x30; 0x45CF80 is rebuilt as SecondarySlot4, 0x45CD60 as SecondarySlot1, 0x45CFB0 as
   SecondarySlot2 and 0x45CD90 as SecondarySlot3); the shared functions 0x45B7D0, 0x45B8C0, 0x45B710, 0x45CFF0, 0x45BE40,
   0x45C550, 0x45C1E0, 0x45C600, 0x45D010, 0x45D050, 0x45D060 and the interface slots 0x458F20, 0x458C10, 0x444A90,
   0x444AA0, 0x4597F0, 0x452DF0, 0x444AC0, 0x459410, 0x459440, 0x459870, 0x459860, 0x459750, 0x459260,
   0x452D90-0x452DD0 (see the notes at the end of CSquadLeaderRole.cpp). */
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/RaceKind.hpp"
#include "msvc6_stream.h"

/* the soldier's type id (slot 0, 0x45B2A0 reads it) */
#define SOLDIER_TYPE_ID  GAME_VAR(int, 0x0062BF80)
/* the soldier's kind number (slot 18, 0x45B290) */
/* the byte copied into +0x49 by the constructor (the owner is not known) */
#define SOLDIER_FLAG_49  GAME_VAR(uint8_t, 0x00731E18)
/* the vtables of the soldier: the primary one at +0, the ISettlerRole part at +0x30 (RTTI offset 48) */
#define SOLDIER_VTABLE_PRIMARY    0x005C967C
#define SOLDIER_VTABLE_SECONDARY  0x005C9664

namespace game {
namespace roles {
namespace settlers {

/* 0x45B200 (thiscall, no arguments; ret 0; returns this). The original runs in an EH frame; its cleanup on an exception is
   not reproduced. The byte at +0x54 is copied from the stack byte [esp+0x0F] of the original frame, which the original
   never writes: its value is undefined there (bug of the original, see BUGS.md); the rebuild stores 0. */
CSoldierRole *CSoldierRole::Construct()
{
    game::roles::ISelectableSettlerRole::Construct();
    mixin.Construct();
    game::tasks::EntityTaskList &queue = this->queue;
    queue.allocator = 0;
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(SOLDIER_VTABLE_PRIMARY);
    mixin.vtable = (void *)SOLDIER_VTABLE_SECONDARY;
    byte48 = 0;
    byte49 = SOLDIER_FLAG_49;
    field4C = 0;
    field50 = 0;
    field60 = 0;
    return this;
}

/* 0x45B350 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Steps, as the original:
   1. ISelectableSettlerRole::Load (0x452CC0), then the mixin's constructor (0x47B320) at +0x30 again.
   2. The byte +0x54 is the low byte of the stream argument's stack slot (the stream's address; unlike the thief's
      stack byte, this one is written by the original's argument, so it is not undefined).
   3. The entity list: a sentinel at +0x58 (self-linked, 0x20 bytes), the count +0x5C = 0.
   4. The vtables (0x5C967C at +0, 0x5C9664 at +0x30), the dword +0x50 = 0.
   5. The version (unsigned): 1 or 2. Otherwise the settler exception (ThrowSettlerLoadError).
   6. Both versions: the int +0x3C, the unsigned +0x40, the count (unsigned), and for each entry an object from the
      persistence registry cast to CEntityTask, pushed at the end of the list, the count +0x5C up by one.
   7. The tail. Version 1: the byte +0x0C and the byte +0x48 (16-bit reads, low byte), the byte +0x49 = the global
      SOLDIER_FLAG_49, the dword +0x4C = 0. Version 2: the byte +0x0C, the byte +0x48, the byte +0x49 (16-bit reads),
      the unsigned +0x4C. */
CSoldierRole &CSoldierRole::Load(msvc6::IStream &stream)
{
    game::roles::ISelectableSettlerRole::Load(stream);
    mixin.Construct();
    game::tasks::EntityTaskList &queue = this->queue;
    queue.allocator = (uint8_t)(uintptr_t)&stream;

    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(SOLDIER_VTABLE_PRIMARY);
    mixin.vtable = (void *)SOLDIER_VTABLE_SECONDARY;
    field50 = 0;

    unsigned version = 0;
    stream >> &version;
    if (version != 1 && version != 2)
        game::roles::ThrowSettlerLoadError();

    stream >> &mixin.target;
    stream >> reinterpret_cast<unsigned *>(&mixin.flags);

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity); /* at the end of the list */
    }

    byteC = game::roles::ReadByteField(stream);
    byte48 = game::roles::ReadByteField(stream);
    if (version == 1) {
        byte49 = SOLDIER_FLAG_49;
        field4C = 0;
    } else {
        byte49 = game::roles::ReadByteField(stream);
        stream >> reinterpret_cast<unsigned *>(&field4C);
    }
    return *this;
}

/* 0x45B2A0 (thiscall, no arguments; ret 0) */
int CSoldierRole::TypeId()
{
    return SOLDIER_TYPE_ID;
}

/* 0x45B290 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CSoldierRole::Kind()
{
    return game::roles::SettlerRoleId::SOLDIER;
}

/* 0x45B590 (slot 1, thiscall, one argument: the stream; ret 4). Steps, as the original:
   1. The base dump ISelectableSettlerRole::Dump (0x452D30, called directly).
   2. ' ', 2 (unsigned), ' '; ' ', mixin.target (int), ' '; ' ', mixin.flags (unsigned), ' '; ' ', queue.size (unsigned), ' '.
   3. Each entry of the queue (sentinel +0x58, circular), in list order: its record's virtual slot 1 (CEntityTask::Write).
   4. The count: the entries from the list head up to the goal's stop node (the dword +0x5C of the object CObjectList[word12];
      read without a null check, as the original does), only when size != 0 and the list is not empty; the count is shown
      when it is below the size, else 0. Written as an int.
   5. ' ', (field50 != 0 ? 1 : 0), ' '; ' ', byte49 (int), ' '; ' ', field4C (unsigned), ' '. */
void CSoldierRole::Dump(msvc6::OStream &stream)
{
    ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << mixin.target << ' ';
    stream << ' ' << mixin.flags << ' ';
    stream << ' ' << queue.size << ' ';

    game::tasks::EntityTaskNode *const sentinel = queue.sentinel;
    for (game::tasks::EntityTaskNode *node = sentinel->next; node != sentinel; node = node->next) {
        game::tasks::CEntityTask *task = &node->record;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(task, 1))(task, &stream);
    }

    uint8_t count = 0;
    if (queue.size != 0 && sentinel->next != sentinel) {
        const game::simulation::ObjectBase *goal = game::simulation::CObjectList::Instance()[word12];
        game::tasks::EntityTaskNode *const stop =
            *reinterpret_cast<game::tasks::EntityTaskNode *const *>(reinterpret_cast<const uint8_t *>(goal) + 0x5C);
        game::tasks::EntityTaskNode *node = sentinel->next;
        while (node != stop) {
            ++count;
            node = node->next;
            if (node == sentinel)
                break;
        }
    }
    const int shown = (static_cast<uint32_t>(count) < queue.size) ? static_cast<int>(count) : 0;
    stream << ' ' << shown << ' ';

    stream << ' ' << (field50 != 0 ? 1 : 0) << ' ';
    stream << ' ' << static_cast<int>(byte49) << ' ';
    stream << ' ' << field4C << ' ';
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::settlers::CSoldierRole *S4R_CSoldierRole_Construct(game::roles::settlers::CSoldierRole *self)
{
    return self->Construct();
}

/* hook entry: 0x45B350 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CSoldierRole_Load(game::roles::settlers::CSoldierRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL int S4R_CSoldierRole_TypeId(game::roles::settlers::CSoldierRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSoldierRole_Kind(game::roles::settlers::CSoldierRole *self)
{
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x45B2B0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the primary vtable, the scalar deleting
   destructor. The body 0x45B2D0 (not rebuilt; a loop over the entity list at +0x58) is called by its address, ret 0. The
   object is freed only with bit 0 of the flags. */
game::roles::settlers::CSoldierRole *game::roles::settlers::CSoldierRole::ScalarDeleting(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x0045B2D0)(this);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CSoldierRole *S4R_CSoldierRole_ScalarDeleting(game::roles::settlers::CSoldierRole *self, unsigned flags)
{
    game::roles::settlers::CSoldierRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x45CF80 (thiscall on the mixin, one argument: the settler; ret 4). Steps, as the original:
   1. The settler's RegisterForLogicUpdate(1) (0x470C70).
   2. The settler's byte +0x46 = 0 (the byte is past ObjectBase, so it is not named).
   3. The primary object (the mixin - 0x30) calls its virtual slot 9 with the settler. */
void game::roles::settlers::CSoldierRole::SecondarySlot4(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    settler->RegisterForLogicUpdate(1);
    reinterpret_cast<uint8_t *>(settler)[0x46] = 0;
    CSoldierRole *owner = PrimaryOfSecondary(sub);
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(owner, 9))(owner, settler);
}

/* the mixin at +0x30 (the secondary sub-object, see the static_assert above) gives back its primary object */
game::roles::settlers::CSoldierRole *game::roles::settlers::CSoldierRole::PrimaryOfSecondary(game::roles::CWarriorBehavior *sub)
{
    return reinterpret_cast<CSoldierRole *>(reinterpret_cast<uint8_t *>(sub) - 0x30);
}

/* the settler's goal check (thiscall on the settler, no arguments; ret 0): the caller keeps all 32 bits of eax (not rebuilt) */
#define ORIG_454550(s)  ((uint32_t (CC_THISCALL *)(void *))0x00454550)(s)
/* the settler's goal check by a value (thiscall on the settler, one argument; ret 4; not rebuilt) */
#define ORIG_454590(s, v)  ((uint32_t (CC_THISCALL *)(void *, uint32_t))0x00454590)(s, v)
/* the shared follow-up of the secondary slots (thiscall on the primary object, the settler and a value; ret 8; not rebuilt). Its
   result is not used by the callers. */
#define ORIG_45CC70(owner, s, v)  ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t))0x0045CC70)(owner, s, v)

/* 0x45CD60 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. r = 0x454550 on the settler (ecx = settler; the full eax is kept).
   2. 0x45CC70 on the primary object (this - 0x30) with the settler and r.
   3. Returns r. */
uint32_t game::roles::settlers::CSoldierRole::SecondarySlot1(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t r = ORIG_454550(settler);
    ORIG_45CC70(PrimaryOfSecondary(sub), settler, r);
    return r;
}

/* 0x45CFB0 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. The settler's position dword is read (+0x18), then the settler's byte +0x46 = 0.
   2. The walker (the settler's +0x54) gets its virtual slot 4 called with the position and 0; the result is v.
   3. r = 0x454590 on the settler with v.
   4. 0x45CC70 on the primary object with the settler and r.
   5. Returns r. */
uint32_t game::roles::settlers::CSoldierRole::SecondarySlot2(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t posBits = *reinterpret_cast<const uint32_t *>(&settler->pos);
    reinterpret_cast<uint8_t *>(settler)[0x46] = 0;
    game::movement::CWalking *walker = static_cast<game::simulation::MovingEntity *>(settler)->walker;
    const uint32_t v = ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(walker, 4))(walker, posBits, 0);
    const uint32_t r = ORIG_454590(settler, v);
    ORIG_45CC70(PrimaryOfSecondary(sub), settler, r);
    return r;
}

/* the soldier's secondary slot 3 sends its events through CLogic +0x24, slot 6 with six arguments (the callee is not named yet):
   the event, the settler's position, the target's position, the fourth value, 0 and 0. The positions are read at each send.
   Returns eax. */
static uint32_t SendSoldierEvent(uint32_t event, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t fourth)
{
    const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
    const uint32_t settlerPos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const uint32_t targetPos = *reinterpret_cast<const uint32_t *>(&target->pos);
    void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))VFUNC(sender, 6))(
        sender, event, settlerPos, targetPos, fourth, 0u, 0u);
}

/* 0x45CD90 (on the mixin, three arguments: the settler, the target id (a), the mode (b); ret 0xC; returns eax). Steps, as the
   original:
   1. The settler's flag 0x8000000 is cleared when it is set.
   2. The group is 1. When the mode is 1 and the target (CObjectList[a], not checked for null, as the original does) has the
      same team as the settler (the table at 0x8076DC by the owner nibble of byte +0x20), the group is 2.
   3. The goal entry is the primary's field60. The word at byte offset 2 * group of the entry's words is the goal word; the goal
      lookup (kind = the settler's race index) gives r. field50 = the dword that r + 4 points to, plus 8; the word at field50 + 0x10
      is set to the target id.
   4. The primary's virtual slot 10 runs on the settler, then the word at field50 + 0x10 is cleared (field50 is read again).
   5. The flag class (flags & 0xF, read after step 4): 3 sends event 7 when the race index is 3, else event 0, with the fourth value
      0xF. 4 sends by the target's type: 0x29..0x2B event 1 with 0xF; 0x3D event 8 with 0xF; 0x3E event 8 with 0xA and then event 8
      with 0x14; 0x3F event 9 with 0xF; any other type returns the type word. Any other class returns the class.
   The value returned is eax of the last call, or the value named above (eax is not changed by the compares in the original).
   Bug of the original kept: the target is used without a null check. */
uint32_t game::roles::settlers::CSoldierRole::SecondarySlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode)
{
    if ((game::simulation::Bits(settler->flags) & 0x08000000u) != 0)
        settler->flags = static_cast<game::simulation::ObjectFlags>(game::simulation::Bits(settler->flags) & ~0x08000000u);

    CSoldierRole *primary = PrimaryOfSecondary(sub);
    uint32_t group = 1;
    if (mode == 1) {
        const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        const int32_t *teams = reinterpret_cast<const int32_t *>(0x008076DCu);
        if (teams[target->Player()] == teams[settler->Player()])
            group = 2;
    }

    uint8_t *entry = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(primary->field60));
    const uint16_t word = game::roles::GoalTable::Word(entry, static_cast<int>(group * 2));
    const int32_t lookup = game::roles::GoalTable::Lookup(static_cast<game::roles::GoalTable *>(ROLE_GOAL_OBJECT),
                                                          settler->Race(), word);
    const uint8_t *lookupEntry = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(static_cast<uint32_t>(lookup)));
    const uint32_t lookupTarget = *reinterpret_cast<const uint32_t *>(lookupEntry + 4);
    primary->field50 = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(lookupTarget)) + 8u;
    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(primary->field50) + 0x10) = static_cast<uint16_t>(targetId);

    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(primary, 10))(primary, settler);
    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(primary->field50) + 0x10) = 0;

    const uint32_t flagClass = game::simulation::Bits(settler->flags) & 0xFu;
    if (flagClass == 3u)
        return SendSoldierEvent(settler->Race() == game::RaceKind::DarkTribe ? 7u : 0u, settler, targetId, 0xFu);
    if (flagClass == 4u) {
        const uint32_t type = settler->type;
        if (type >= 0x29u && type <= 0x2Bu)
            return SendSoldierEvent(1u, settler, targetId, 0xFu);
        if (type == 0x3Du)
            return SendSoldierEvent(8u, settler, targetId, 0xFu);
        if (type == 0x3Eu) {
            SendSoldierEvent(8u, settler, targetId, 0xAu);
            return SendSoldierEvent(8u, settler, targetId, 0x14u);
        }
        if (type == 0x3Fu)
            return SendSoldierEvent(9u, settler, targetId, 0xFu);
        return type;
    }
    return flagClass;
}

CC_THISCALL uint32_t S4R_CSoldierRole_SecondarySlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode)
{
    uint32_t result = game::roles::settlers::CSoldierRole::SecondarySlot3(self, settler, targetId, mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSoldierRole_SecondarySlot1(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler)
{
    uint32_t result = game::roles::settlers::CSoldierRole::SecondarySlot1(self, settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSoldierRole_SecondarySlot2(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler)
{
    uint32_t result = game::roles::settlers::CSoldierRole::SecondarySlot2(self, settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSoldierRole_SecondarySlot4(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler)
{
    game::roles::settlers::CSoldierRole::SecondarySlot4(self, settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSoldierRole_Dump(game::roles::settlers::CSoldierRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
