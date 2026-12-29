/**
 * @file CSoldierRole.cpp
 * @brief CSoldierRole (RTTI, vtables 0x5C967C primary, 0x5C9664 secondary), the base of CSaboteurRole and CSquadLeaderRole
 * @details
 *   `src/game/roles/settlers/CSoldierRole.cpp` (with `CSoldierRole.hpp`)
 *   Construct (0x45B200: calls ISelectableSettlerRole::Construct, the mixin Construct at +0x30, the list sentinel of 0x20 bytes at +0x58, the vtables, the byte +0x49 = the global `CSoldierRole::InitialAttackCharges()` (0x731E18), the dwords +0x4C, +0x50, +0x60 cleared; hooked). Original: the EH cleanup frame, and the rest of the class (see the .cpp header). Byte +0x54 is stored as 0 (uninitialised in the original, BUGS.md row 138). Load (0x45B350: ISelectableSettlerRole::Load, the mixin Construct at +0x30 again, the byte +0x54 = the low byte of the stream argument, the list at +0x58 with the count at +0x5C, the vtables, the dword +0x50; the version (1 or 2, else ThrowSettlerLoadError); the int +0x3C, the unsigned +0x40 and the entity list read through ReadEntityObject and EntityTaskList::PushBack as in CThiefRole::Load; the tails differ: version 1 stores the global CSoldierRole::InitialAttackCharges() at +0x49 and 0 at +0x4C, version 2 reads both from the stream; hooked). Original: the EH cleanup frames, and the rest of the class (see the .cpp header). Checked: checkrets 2162 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the known file probes (0xE06D7363). No seed-trace comparison was run for Load, and the log does not show whether a soldier was in that save.
 */

/* CSoldierRole.cpp - CSoldierRole (CSoldierRole.hpp): 0x45B200 (Construct), 0x45B350 (Load), 0x45B2A0 (TypeId), 0x45B290 (Kind),
   0x45B590 (Dump, slot 1), 0x45B2D0 (DestructorBody), 0x45B860 (RoleStep) and 0x45BF10 (StartGoalPath).
   Not rebuilt yet (original code): the secondary-subobject function 0x47B350 (they
   run with this = object + 0x30; 0x45CF80 is rebuilt as SecondarySlot4, 0x45CD60 as SecondarySlot1, 0x45CFB0 as
   SecondarySlot2 and 0x45CD90 as SecondarySlot3); 0x45B8C0 (Slot7) and 0x45C600 (ConvertEventIntoGoal) are rebuilt; the shared functions 0x45B7D0, 0x45B710, 0x45CFF0, 0x45BE40,
   0x45C550, 0x45C1E0, 0x45D010, 0x45D050, 0x45D060 and the interface slots 0x458F20, 0x458C10, 0x444A90,
   0x444AA0, 0x4597F0, 0x452DF0, 0x444AC0, 0x459410, 0x459440, 0x459870, 0x459860, 0x459750, 0x459260,
   0x452D90-0x452DD0 (see the notes at the end of CSquadLeaderRole.cpp). */
#include "config/ConfigVariables.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/map/NeighbourWalk.hpp"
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
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/RaceKind.hpp"
#include "game/roles/CEventHelper.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/AlertSlots.hpp"
#include "game/map/HexDistance.hpp"
#include "resources/CGfxManager.hpp"
#include "CInputProcessor.hpp"
#include "msvc6_stream.h"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/states/CStateGame.hpp"
#include "game/CGroupMgr.hpp"
#include "game/roles/SettlerTables.hpp"

namespace {

/* the dword table at 0x731D7C by the settler's race: the damage scale of the random step */
uint32_t RaceDamageScale(uint32_t race) { return (&game::roles::SettlerTables::Instance().raceDamageScale[0])[race]; }

/* the dword table at 0x629FC0 by the settler's type: the factor of the spiral walk's values */
uint32_t SpiralWalkScale(uint32_t type) { return GAME_VAR(uint32_t, 0x00629FC0u + 4u * type); }

/* the dword table at 0x731CCC by the settler's type: the threshold of the second random step */
uint32_t TypeChanceThreshold(uint32_t type) { return reinterpret_cast<const uint32_t *>(reinterpret_cast<uint8_t *>(game::roles::SettlerTables::Instance().entries) + 0x3B84)[type]; /* 0x731CCC, inside the entries */ }

} /* namespace */

/* the soldier's type id (slot 0, 0x45B2A0 reads it) */
/* the soldier's kind number (slot 18, 0x45B290) */
/* the byte copied into +0x49 by the constructor (the owner is not known) */
/* the vtables of the soldier: the primary one at +0, the ISettlerRole part at +0x30 (RTTI offset 48) */
#define SOLDIER_VTABLE_PRIMARY    0x005C967Cu
#define SOLDIER_VTABLE_SECONDARY  0x005C9664u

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
    attackCharges = CSoldierRole::InitialAttackCharges();
    lastRechargeTick = 0;
    pendingJob = 0;
    goalEntry = 0;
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
      CSoldierRole::InitialAttackCharges(), the dword +0x4C = 0. Version 2: the byte +0x0C, the byte +0x48, the byte +0x49 (16-bit reads),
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
    pendingJob = 0;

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

    queueSkipCount = game::roles::ReadByteField(stream);
    byte48 = game::roles::ReadByteField(stream);
    if (version == 1) {
        attackCharges = CSoldierRole::InitialAttackCharges();
        lastRechargeTick = 0;
    } else {
        attackCharges = game::roles::ReadByteField(stream);
        stream >> reinterpret_cast<unsigned *>(&lastRechargeTick);
    }
    return *this;
}

/* 0x45B2A0 (thiscall, no arguments; ret 0) */
int CSoldierRole::TypeId()
{
    return CSoldierRole::GlobalTypeId();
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
   4. The count: the entries from the list head up to the goal's stop node (the dword +0x5C of the object CObjectList[settlerId];
      read without a null check, as the original does), only when size != 0 and the list is not empty; the count is shown
      when it is below the size, else 0. Written as an int.
   5. ' ', (pendingJob != 0 ? 1 : 0), ' '; ' ', attackCharges (int), ' '; ' ', lastRechargeTick (unsigned), ' '. */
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
        task->CallWrite(stream);
    }

    uint8_t count = 0;
    if (queue.size != 0 && sentinel->next != sentinel) {
        const game::simulation::ObjectBase *goal = game::simulation::CObjectList::Instance()[settlerId];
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

    stream << ' ' << (pendingJob != 0 ? 1 : 0) << ' ';
    stream << ' ' << static_cast<int>(attackCharges) << ' ';
    stream << ' ' << lastRechargeTick << ' ';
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
   destructor. The body DestructorBody (0x45B2D0) runs first. The object is freed only with bit 0 of the flags. */
game::roles::settlers::CSoldierRole *game::roles::settlers::CSoldierRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x45B2D0 (thiscall, no arguments; ret 0; no result). Steps, as the original:
   1. The primary vtable 0x5C967C at +0, pendingJob cleared (the original stores 0 only when it is not 0; the result is the same),
      the secondary vtable 0x5C9664 at +0x30 (the mixin's).
   2. Loop from the first node of the queue up to the sentinel: the node after it is read first, the node is unlinked
      (prev->next = next, next->prev = prev), freed (operator delete 0x5AFEF6) and the size goes down by one.
   3. The sentinel is freed; the sentinel and the size are cleared.
   4. ISelectableSettlerRole::ResetBaseVtable (0x452CB0) stores the base vtable 0x5C67A8 at +0.
   The eax at the ret is the one left by the free and the reset (the reset does not write it). No caller reads it: 0x45B2B0 returns
   this; the tail jumps (0x44E4DD, 0x44E53D, 0x4529AD, 0x459B6D) and the unwind jumps (0x5B3643, 0x5B3B43, 0x5B3BC3) come from
   destructors and cleanups that return nothing. */
void game::roles::settlers::CSoldierRole::DestructorBody()
{
    game::tasks::EntityTaskList &queue = this->queue;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(SOLDIER_VTABLE_PRIMARY);
    pendingJob = 0;
    mixin.vtable = (void *)SOLDIER_VTABLE_SECONDARY;

    game::tasks::EntityTaskNode *const sentinel = queue.sentinel;
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *current = node;
        node = current->next;
        current->prev->next = current->next;
        current->next->prev = current->prev;
        CALL_OPERATOR_DELETE(current);
        queue.size -= 1;
    }
    CALL_OPERATOR_DELETE(sentinel);
    queue.sentinel = nullptr;
    queue.size = 0;
    game::roles::ISelectableSettlerRole::ResetBaseVtable();
}

CC_THISCALL void S4R_CSoldierRole_DestructorBody(game::roles::settlers::CSoldierRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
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
    owner->ReleaseStep(settler);
}

/* the mixin at +0x30 (the secondary sub-object, see the static_assert above) gives back its primary object */
game::roles::settlers::CSoldierRole *game::roles::settlers::CSoldierRole::PrimaryOfSecondary(game::roles::CWarriorBehavior *sub)
{
    return reinterpret_cast<CSoldierRole *>(reinterpret_cast<uint8_t *>(sub) - 0x30);
}

/* the settler's goal check (thiscall on the settler, no arguments; ret 0): the caller keeps all 32 bits of eax (not rebuilt) */
/* the shared follow-up of the secondary slots (thiscall on the primary object, the settler and a value; ret 8; not rebuilt). Its
   result is not used by the callers. */

/* 0x45CD60 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. goalValue = 0x454550 on the settler (ecx = settler; the full eax is kept).
   2. 0x45CC70 on the primary object (this - 0x30) with the settler and goalValue.
   3. Returns goalValue. */
uint32_t game::roles::settlers::CSoldierRole::SecondarySlot1(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t goalValue = static_cast<game::simulation::MovingEntity *>(settler)->GoalCheck();
    static_cast<game::roles::ISettlerRole *>(PrimaryOfSecondary(sub))->StartSettlerStep(settler, goalValue);
    return goalValue;
}

/* 0x45CFB0 (on the mixin, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. The settler's position dword is read (+0x18), then the settler's byte +0x46 = 0.
   2. The walker (the settler's +0x54) gets its virtual slot 4 called with the position and 0; the result is scanResult.
   3. goalValue = 0x454590 on the settler with scanResult.
   4. 0x45CC70 on the primary object with the settler and goalValue.
   5. Returns goalValue. */
uint32_t game::roles::settlers::CSoldierRole::SecondarySlot2(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler)
{
    const uint32_t posBits = *reinterpret_cast<const uint32_t *>(&settler->pos);
    reinterpret_cast<uint8_t *>(settler)[0x46] = 0;
    game::movement::CWalking *walker = static_cast<game::simulation::MovingEntity *>(settler)->walker;
    const uint32_t scanResult = static_cast<uint32_t>(walker->CallScan(static_cast<int>(posBits), 0));
    const uint32_t goalValue = static_cast<game::simulation::MovingEntity *>(settler)->GoalValue(scanResult); /* 0x454590: the settler's goal check */
    static_cast<game::roles::ISettlerRole *>(PrimaryOfSecondary(sub))->StartSettlerStep(settler, goalValue);
    return goalValue;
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
   3. The goal entry is the primary's goalEntry. The word at byte offset 2 * group of the entry's words is the goal word; the goal
      lookup (kind = the settler's race index) gives lookupEntry. pendingJob = the dword that lookupEntry + 4 points to, plus 8; the word at pendingJob + 0x10
      is set to the target id.
   4. The primary's virtual slot 10 runs on the settler, then the word at pendingJob + 0x10 is cleared (pendingJob is read again).
   5. The flag class (flags & 0xF, read after step 4): 3 sends event 7 when the race index is 3, else event 0, with the fourth value
      0xF. 4 sends by the target's type: 0x29..0x2B event 1 with 0xF; 0x3D event 8 with 0xF; 0x3E event 8 with 0xA and then event 8
      with 0x14; 0x3F event 9 with 0xF; any other type returns the type word. Any other class returns the class.
   The value returned is eax of the last call, or the value named above (eax is not changed by the compares in the original).
   Bug of the original kept: the target is used without a null check. */
uint32_t game::roles::settlers::CSoldierRole::SecondarySlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t mode)
{
    if (settler->HasFlag(game::simulation::ObjectFlags::Bit27))
        settler->RemoveFlag(game::simulation::ObjectFlags::Bit27);

    CSoldierRole *primary = PrimaryOfSecondary(sub);
    uint32_t group = 1;
    if (mode == 1) {
        const game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        if (game::CPlayerManager::Team(target->Player()) == game::CPlayerManager::Team(settler->Player()))
            group = 2;
    }

    uint8_t *entry = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(primary->goalEntry));
    const uint16_t word = game::roles::GoalTable::Word(entry, static_cast<int>(group * 2));
    const int32_t lookup = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(),
                                                          settler->Race(), word);
    const uint8_t *lookupEntry = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(static_cast<uint32_t>(lookup)));
    const uint32_t lookupTarget = *reinterpret_cast<const uint32_t *>(lookupEntry + 4);
    primary->pendingJob = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(lookupTarget)) + 8u;
    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(primary->pendingJob) + 0x10) = static_cast<uint16_t>(targetId);

    primary->LogicStep(settler);
    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(primary->pendingJob) + 0x10) = 0;

    const game::simulation::ObjectClass flagClass = settler->FlagClass();
    if (flagClass == game::simulation::ObjectClass::Bowman)
        return SendSoldierEvent(settler->Race() == game::RaceKind::DarkTribe ? 7u : 0u, settler, targetId, 0xFu);
    if (flagClass == game::simulation::ObjectClass::SpecialUnit) {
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
    return static_cast<uint32_t>(flagClass);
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

/* ===== 0x45C600: ConvertEventIntoGoal (slot 14 of the secondary vtable 0x5C9664) ===== */

/* the case of each event type - 1 (0..27; the byte table at 0x45CC4C). The case numbers index the dword table at 0x45CC30:
   0 = type 1 (0x45C99F), 1 = types 7 and 9 (0x45C62F), 2 = type 17 (0x45C73C), 3 = type 24 (0x45C9DD), 4 = type 25 (0x45C687),
   5 = type 28 (0x45CB2C), 6 = the default (0x45CC01): every other type, and the types above 28. */
static const uint8_t kConvertCaseOfType[28] = {0, 6, 6, 6, 6, 6, 1, 6, 1, 6, 6, 6, 6, 6, 6, 6, 2, 6, 6, 6, 6, 6, 6, 3, 4, 6, 6, 5};

/* the role type table entry (44 bytes each, at 0x72E148) of the settler's type and race: the index is type + 70 * race */
static uint8_t *RoleTypeEntry(const game::simulation::ObjectBase *settler)
{
    const uint32_t index = settler->type + 70u * (settler->playerAndRace & 0x0Fu);
    return reinterpret_cast<uint8_t *>(&game::roles::SettlerTypeEntry::At(index));
}

/* the word that the entry's pointer at +0x1C points to (read by 0x45C9DD and 0x45CB2C) */
static uint16_t EntryGoalWord(const uint8_t *entry)
{
    const uint32_t pointer = *reinterpret_cast<const uint32_t *>(entry + 0x1C);
    return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(pointer));
}

/* the mixin's virtual slot 0 (CWarriorBehavior::Init, 0x47B350; thiscall, three arguments: the settler, the target, the flags) */
static void InitMixin(game::roles::CWarriorBehavior *mixin, game::simulation::ObjectBase *settler, int target, uint32_t flags)
{
    mixin->CallInit(settler, target, flags);
}

/* the AI's event (virtual slot 11 of CAIMain, 0x50B0F0; thiscall, four arguments: the type, the player, the id, the data) */
static void SendAiEvent(int type, uint32_t player, uint32_t id, uint32_t data)
{
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    ai->CallEvent(static_cast<uint32_t>(type), static_cast<int32_t>(player), static_cast<int32_t>(id), static_cast<int32_t>(data));
}

/* the goal record of StartGoalPath: the vtable 0x5C3018, the fixed fields (dir and duration 0xFF, the trigger and the words
   0x10 and 0x12 zero, visible and forward 1, the entity byte zero) and the given type, frames, job and position */
static game::tasks::CEntityTask GoalRecord(uint8_t type, uint8_t frames, uint16_t gfxJob, uint16_t x, uint16_t y)
{
    game::tasks::CEntityTask rec = {};
    rec.vtbl = reinterpret_cast<void *>(0x005C3018u);
    rec.type = type;
    rec.dir = 0xFF;
    rec.duration = 0xFF;
    rec.frames = frames;
    rec.x = x;
    rec.y = y;
    rec.gfxJob = gfxJob;
    rec.visible = 1;
    rec.forward = 1;
    return rec;
}

/* 0x45BF10 (thiscall on the role, four arguments: the settler, x, y, mode; ret 0x10; returns al). Steps, as the original:
   1. Mode bit 0: the settler's position (x low word, y high word) and the arguments give HexDistance (x - x0, y - y0); bit 1 is
      cleared; when the distance is below 3, bit 0 is cleared too. Bit 0 is read first, from the argument.
   2. The queue: when its size is above 0 and bit 1 (of the mode after step 1) is set, the settler's task (+0x5C) is not of
      type 0x11 and the size is above 1: when the last node is of type 0x11 it is erased (the flag stays 0). Otherwise every
      node is erased (EraseRange from the first node up to the sentinel) and the flag becomes 1. A size of 0 or less gives 1.
   3. The first job of the settler's race and type (GfxSettlerFirstJob) and the frame count of it (GfxSettlerFrames, dir 2).
   4. The state: 9 when mode bit 3, else 8 when bit 2, else 7.
   5. Bit 0: a record at the end of the queue with the settler's position (x low word, y high word), the state, the frames and
      the job. Then always a record at the end with the arguments x and y and the same state. Then always a record at the
      end of type 0x11 with x = the low word of mode and y = 0. The records are the CEntityTask fields of GoalRecord.
      (The original's record 2 is an inline push_back with the same final state as PushBack.)
   6. The settler's task list (+0x58) is the queue and its word +0x48 is 0xFFFF. Then, when the flag is 0, the result is 0.
   7. Otherwise the settler's task (+0x5C) is the first node, the role's pendingJob is 0, and the role's virtual slot 10 runs
      with the settler (0x45C1E0, ret 4, its result is not used); the result is 1.
   The original's branch for a null queue address (0x45C1B2, the task set to 0) is not reproduced: the queue is the role's
   member at +0x54, so its address is never 0. Bit 0 of mode is tested in the argument's low byte (al). The out pointers the
   original writes into the argument slots are not reproduced: the settler and mode are held in registers. */
bool game::roles::settlers::CSoldierRole::StartGoalPath(game::simulation::ObjectBase *settler, uint32_t x, uint32_t y, uint32_t mode)
{
    game::tasks::EntityTaskList &queue = this->queue;
    game::simulation::MovingEntity *moving = static_cast<game::simulation::MovingEntity *>(settler);
    bool ok = false;

    if ((mode & 1u) != 0) {
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
        const int32_t xs = static_cast<int32_t>(pos & 0xFFFFu);
        const int32_t ys = static_cast<int32_t>(pos) >> 16;
        mode &= ~2u;
        if (game::map::HexDistance(static_cast<int32_t>(x) - xs, static_cast<int32_t>(y) - ys) < 3)
            mode &= ~1u;
    }

    const int32_t count = static_cast<int32_t>(queue.size);
    if (count > 0) {
        const bool bit1 = ((mode >> 1) & 1u) != 0;
        if (bit1 && moving->task->record.type != 0x11 && count > 1) {
            if (queue.sentinel->prev->record.type == 0x11)
                queue.Erase(queue.sentinel->prev);
        } else {
            queue.EraseRange(queue.sentinel->next, queue.sentinel);
            ok = true;
        }
    } else {
        ok = true;
    }

    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const int race = static_cast<int>(settler->Race());
    const uint16_t type = static_cast<uint16_t>(settler->type);
    const unsigned first = S4R_GfxSettlerFirstJob(gfx, race, static_cast<int>(type));
    const unsigned frames = S4R_GfxSettlerFrames(gfx, race, first, 2);

    const uint8_t goalState = (mode & 8u) != 0 ? 9 : ((mode & 4u) != 0 ? 8 : 7);
    const uint8_t frameByte = static_cast<uint8_t>(frames);
    const uint16_t firstWord = static_cast<uint16_t>(first);

    if ((mode & 1u) != 0) {
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
        const game::tasks::CEntityTask settlerRecord = GoalRecord(goalState, frameByte, firstWord, static_cast<uint16_t>(pos & 0xFFFFu),
                                                                  static_cast<uint16_t>(pos >> 16));
        queue.PushBack(&settlerRecord);
    }
    const game::tasks::CEntityTask destinationRecord = GoalRecord(goalState, frameByte, firstWord, static_cast<uint16_t>(x), static_cast<uint16_t>(y));
    queue.PushBack(&destinationRecord);
    const game::tasks::CEntityTask markerRecord = GoalRecord(0x11, frameByte, firstWord, static_cast<uint16_t>(mode), 0);
    queue.PushBack(&markerRecord);

    moving->taskList = &queue;
    moving->word48 = 0xFFFF;
    if (!ok)
        return false;

    moving->task = queue.sentinel->next;
    pendingJob = 0;
    LogicStep(settler);
    return true;
}

CC_THISCALL bool S4R_CSoldierRole_StartGoalPath(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler, uint32_t x, uint32_t y, uint32_t mode)
{
    const bool result = self->StartGoalPath(settler, x, y, mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x45CCD0 (thiscall on the role, two arguments: the settler, the target id; ret 8): see CSoldierRole.hpp */
void game::roles::settlers::CSoldierRole::SetTargetGoal(game::simulation::ObjectBase *settler, uint32_t targetId)
{
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
    const int targetWord48 = static_cast<int>(*reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(target) + 0x48));
    mixin.CallInit(settler, targetWord48, 0x200000u);

    uint8_t *entry = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(goalEntry));
    const uint16_t word = game::roles::GoalTable::Word(entry, 0);
    const int lookup = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(), settler->Race(), word);
    settler->CallSetGoal(lookup, word);
    settler->RemoveFlag(game::simulation::ObjectFlags::Selected | game::simulation::ObjectFlags::SettlerGoal);

    if (target->type != 0x18)
        SendAiEvent(0x12, settler->Player(), static_cast<uint32_t>(settler->id), static_cast<uint32_t>(this->targetId));   /* the role's word +0x20, not the argument */
}

void CC_THISCALL S4R_CSoldierRole_SetTargetGoal(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler, uint32_t targetId)
{
    self->SetTargetGoal(settler, targetId);
    S4R_NO_TAIL_JUMP();
}

/* 0x454700 (thiscall on the settler, one argument: the id; ret 4; rebuilt as S4R_ObjectBase_GiveOwnIdTo) */
static void CallSettlerId(game::simulation::ObjectBase *settler, uint32_t id)
{
    S4R_ObjectBase_GiveOwnIdTo(settler, id);
}

/* 0x526010 (cdecl, one argument: the object; the CWalking registration) */
static void CallReregister(game::simulation::ObjectBase *object)
{
    reinterpret_cast<game::movement::CWalking *>(object)->Reregister();
}

/* 0x45C600 (thiscall, two arguments: the settler, the event; ret 8). Steps, as the original:
   1. The event type - 1 (unsigned) selects the case of kConvertCaseOfType; above 27 it is the default.
   2. Case 0 (type 1, 0x45C99F): the role's word +0x20 (the target id): when not 0, 0x45CCD0 (settler, targetId); else the role's
      virtual slot 16 with (settler, -1).
   3. Cases 1 (types 7 and 9, 0x45C62F): when the settler's flag 0x2000 is clear: set it, 0x454010 (GoalTable::SendOwnGoal), the
      mixin's Init (settler, -1, 0), state = 0x1B, the AI event (0x15, the settler's player, the settler's id, the event's
      objectId). With the flag set: returns at once.
   4. Case 2 (type 17, 0x45C73C): when the settler's flag 0x2000 is clear: set 0x80000000 and return. Else, when the event's
      subType is not 13 return; when CEventHelper::Take takes the event, return. Otherwise the search of the cell of the event's
      flag word (x low word, y high word; only when it is positive as a signed dword, the role's word +0x20 is 0, the settler's
      flag 0x2000 is set and the cell flag 1 is set): the spiral offsets (count = the word at 0x66E5D2, offsets at 0x66E6EC, 4
      bytes each: dx, dy; from index 0 to count inclusive) inside the map, the object at the cell (kind 8, class nibble 0xC, the
      same owner nibble as the settler), its position word (+0x4C) and the settler's position: the tile word of the position's
      record (the dword at 0x9040FC + 20 * tile) must be equal in the low word. For the first such object: when 0x433C20 (on the
      object's +0x58, the settler's type class byte) allows it, 0x454700 (settler, id) and 0x45CCD0 (settler, id) run and the
      function returns (the flag 0x80000000 is not set). Otherwise the tail: 0x45BF10 (settler, x, y, the event's objectId) with
      x and y from the event's entity dword, then the flag 0x80000000.
   5. Case 3 (type 24, 0x45C9DD): the object of the event's objectId: its virtual slot 35 (1, the settler's id); when it returns a
      position that is not 0 and the object's flag 0x3000000 is set: 0x45BF10 (settler, x, y, 0), then the goal lookup (the
      type table's word and race) and the settler's virtual slot 28 with
      (lookup, word). Then, when the settler's owner is the local player, 0x4AF230 (CInputProcessor::RemoveId, the id). The object's
      virtual slot 41 with the id. The flags &= ~0x2200. The manager's virtual slot 7 with the id. The AI event (0x12, the owner,
      the id, targetId). Otherwise (fail path): the flag 0x2000 set, the goal lookup (the race and the settler's type word) and the
      settler's virtual slot 28 with (lookup, type).
   6. Case 4 (type 25, 0x45C687): 0x455660 (CSettlers::Report: the settler's id, x, y of the event's entity), 0x526010 (the
      settler), the flags = (flags & ~0x8000) | 0x2100, the mixin's Init (settler, -1, 0), state = 0x1B; when the race nibble is
      not 3, the AI event (0x15, the player, the id, targetId). Then, when the flag byte bit 0x20 is set: the flying entity of targetId
      (0x46F3D0), its virtual slot 16 with the settler's id.
   7. Case 5 (type 28, 0x45CB2C): the flying entity of the event's objectId; null or flag 0x4000000 set: flag 0x80000000 and return.
      Its position (+0x18): 0 returns. Else 0x45BF10 (settler, x, y, 0), the mixin's Init (settler, position, 0x200000), the goal
      lookup (the race and the word of the type table entry's pointer) and the settler's virtual slot 28 with (lookup, word); the
      flags &= ~0x2200; the object's virtual slot 28 with the settler's id.
   8. The default (0x45CC01): when the settler's flag 0x20000000 is clear, the trace (0x62C004, the event's type) and the
      settler's RegisterForLogicUpdate(1).
   The original's eax at the exits is the value of the last callee (or the flags of the settler in some early returns); it is not
   reproduced: the result is void. The EH frame of the original is not used (none in this function). */
void game::roles::settlers::CSoldierRole::ConvertEventIntoGoal(game::simulation::ObjectBase *settler, game::roles::RoleEvent *event)
{
    const uint32_t type = event->type;
    const uint32_t index = type - 1u;
    const uint8_t caseIndex = index > 0x1Bu ? 6 : kConvertCaseOfType[index];

    switch (caseIndex) {
    case 0: /* type 1 */
        if (targetId != 0)
            SetTargetGoal(settler, targetId);
        else
            ReleaseVirtual(settler, -1);
        return;

    case 1: /* types 7 and 9 */
    {
        if (settler->HasFlag(game::simulation::ObjectFlags::SettlerGoal))
            return;
        settler->AddFlag(game::simulation::ObjectFlags::SettlerGoal);
        game::roles::GoalTable::SendOwnGoal(settler);
        InitMixin(&mixin, settler, -1, 0u);
        state = 0x1B;
        SendAiEvent(0x15, settler->Player(), settler->id, event->objectId);
        return;
    }

    case 2: /* type 17 */
    {
        if (settler->HasNoFlag(game::simulation::ObjectFlags::SettlerGoal)) {
            settler->AddFlag(game::simulation::ObjectFlags::EventPending);
            return;
        }
        if (event->subType != 13u)
            return;
        if (game::roles::CEventHelper::Take(this, settler, event))
            return;

        const uint32_t objectId = event->objectId;
        const uint32_t entity = event->entity;
        const uint32_t pos = event->flags;
        const int32_t x = static_cast<int32_t>(pos & 0xFFFFu);
        const int32_t y = static_cast<int32_t>(pos) >> 16;

        if (static_cast<int32_t>(pos) > 0 && targetId == 0 && settler->HasFlag(game::simulation::ObjectFlags::SettlerGoal)) {
            const int32_t width = game::map::Landscape::Get().Size();
            const uint8_t *flagGrid = game::map::Landscape::Get().CellFlags();
            const int32_t cell = width * y + x;
            if ((flagGrid[cell] & 1u) != 0) {
                const uint16_t *tiles = game::map::Landscape::Get().TileIds();
                const uint16_t tile = tiles[cell];
                const game::map::TileRecord &tileRecord = game::map::TileRecord::At(tile);
                const uint32_t settlerPlayer = settler->Player();
                if (tileRecord.OwningPlayer() == settlerPlayer) {
                    const uint32_t settlerPlayerAndRace = settler->playerAndRace;
                    const uint16_t *objectIds = game::map::Landscape::Get().CellWords();
                    const int32_t count = game::roles::settlers::CSoldierRole::GarrisonCount();
                    const int8_t *offsets = reinterpret_cast<const int8_t *>(static_cast<uintptr_t>(0x0066E6ECu));
                    const uint16_t *posGrid = game::map::Landscape::Get().TerritoryIndex();
                    const uint32_t settlerPos = *reinterpret_cast<const uint32_t *>(&settler->pos);
                    uint32_t foundId = 0;
                    bool found = false;

                    for (int32_t i = 0; i <= count; ++i) {
                        const int32_t offsetX = offsets[4 * i];
                        const int32_t offsetY = offsets[4 * i + 1];
                        const uint32_t cellX = static_cast<uint32_t>(offsetX + x);
                        const uint32_t cellY = static_cast<uint32_t>(offsetY + y);
                        if (cellX >= static_cast<uint32_t>(width) || cellY >= static_cast<uint32_t>(width))
                            continue;
                        const uint32_t cellIndex = cellY * static_cast<uint32_t>(width) + cellX;
                        const uint16_t id = objectIds[cellIndex];
                        if (id == 0)
                            continue;
                        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
                        if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 8u)
                            continue;
                        if (obj->FlagClass() != game::simulation::ObjectClass::Building)
                            continue;
                        if (((obj->playerAndRace ^ settlerPlayerAndRace) & 0xF0u) != 0)
                            continue;

                        const uint32_t objPos = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x4C);
                        const int32_t objCell = (static_cast<int32_t>(objPos) >> 16) * width + static_cast<int32_t>(objPos & 0xFFFFu);
                        const int32_t settlerCell = (static_cast<int32_t>(settlerPos) >> 16) * width
                                                    + static_cast<int32_t>(settlerPos & 0xFFFFu);
                        const uint16_t objectTile = posGrid[objCell];
                        const uint16_t settlerTile = posGrid[settlerCell];
                        const uint32_t objectSector = game::map::TileRecord::At(objectTile).SectorKey();
                        const uint32_t settlerSector = game::map::TileRecord::At(settlerTile).SectorKey();
                        if (objectSector == settlerSector) {
                            found = true;
                            foundId = id;
                            break;
                        }
                    }

                    if (found) {
                        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[foundId];
                        const uint8_t classByte = game::simulation::TypeByteTable::Entries()[settler->type];
                        const uint32_t objOwner = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x58);
                        const uint8_t allowed = reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(static_cast<uintptr_t>(objOwner))
                                                 ->ReserveClassPlace(static_cast<int32_t>(classByte)) ? 1 : 0;
                        if (allowed != 0) {
                            CallSettlerId(settler, foundId);
                            SetTargetGoal(settler, foundId);
                            return;
                        }
                    }
                }
            }
        }

        /* the tail (0x45C928) */
        StartGoalPath(settler, entity & 0xFFFFu, static_cast<uint32_t>(static_cast<int32_t>(entity) >> 16), objectId);
        settler->AddFlag(game::simulation::ObjectFlags::EventPending);
        return;
    }

    case 3: /* type 24 */
    {
        uint8_t *entry = RoleTypeEntry(settler);
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[event->objectId];
        const uint32_t settlerId = settler->id;
        const uint32_t targetPosition = ((uint32_t (CC_THISCALL *)(void *, int, uint32_t))VFUNC(obj, 35))(obj, 1, settlerId);
        if (targetPosition != 0 && obj->HasFlag(game::simulation::ObjectFlags::UnderConstruction | game::simulation::ObjectFlags::Bit25)) {
            StartGoalPath(settler, targetPosition & 0xFFFFu, static_cast<uint32_t>(static_cast<int32_t>(targetPosition) >> 16), 0u);
            const uint16_t word = EntryGoalWord(entry);
            const int lookup = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(),
                                                              settler->Race(), word);
            settler->CallSetGoal(lookup, word);
            if (static_cast<int32_t>(settler->Player()) == game::CPlayerManager::LocalPlayer())
                reinterpret_cast<game::CInputProcessor *>(static_cast<uintptr_t>(reinterpret_cast<uintptr_t>(::game::CInputProcessor::ByteAt(0x0))))->RemoveId(static_cast<int>(settlerId));
            ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(obj, 41))(obj, settlerId);
            settler->RemoveFlag(game::simulation::ObjectFlags::Selected | game::simulation::ObjectFlags::SettlerGoal);
            ::CGroupMgr::Current()->CallProcessTable(settlerId);
            SendAiEvent(0x12, settler->Player(), settlerId, targetId);
            return;
        }
        /* the fail path (0x45CAF7) */
        settler->AddFlag(game::simulation::ObjectFlags::SettlerGoal);
        const uint16_t typeWord = settler->type;
        const int lookup = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(),
                                                          settler->Race(), typeWord);
        settler->CallSetGoal(lookup, typeWord);
        return;
    }

    case 4: /* type 25 */
    {
        const uint32_t entity = event->entity;
        const uint32_t settlerId = settler->id;
        game::simulation::CSettlers::Instance()
            .Report(static_cast<int>(settlerId), static_cast<int>(entity & 0xFFFFu), static_cast<int>(static_cast<int32_t>(entity) >> 16));
        CallReregister(settler);
        settler->RemoveFlag(game::simulation::ObjectFlags::Held);
        settler->AddFlag(game::simulation::ObjectFlags::Visible | game::simulation::ObjectFlags::SettlerGoal);
        InitMixin(&mixin, settler, -1, 0u);
        state = 0x1B;
        if ((settler->playerAndRace & 0x0Fu) != 3u)
            SendAiEvent(0x15, settler->Player(), settler->id, targetId);
        if (settler->HasNoFlag(game::simulation::ObjectFlags::Bit5))
            return;
        game::simulation::ObjectBase *flyer = game::simulation::FlyingEntityOfId(targetId);
        if (flyer != nullptr)
            flyer->CallNotifyObjectReleased(static_cast<int>(settlerId));
        return;
    }

    case 5: /* type 28 */
    {
        uint8_t *entry = RoleTypeEntry(settler);
        game::simulation::ObjectBase *obj = game::simulation::FlyingEntityOfId(static_cast<int>(event->objectId));
        if (obj == nullptr || obj->HasFlag(game::simulation::ObjectFlags::OutOfAction)) {
            settler->AddFlag(game::simulation::ObjectFlags::EventPending);
            return;
        }
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(&obj->pos);
        if (pos == 0)
            return;
        StartGoalPath(settler, pos & 0xFFFFu, static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16), 0u);
        InitMixin(&mixin, settler, static_cast<int>(pos), 0x200000u);
        const uint16_t word = EntryGoalWord(entry);
        const int lookup = game::roles::GoalTable::Lookup(game::roles::GoalTable::Current(),
                                                          settler->Race(), word);
        settler->CallSetGoal(lookup, word);
        settler->RemoveFlag(game::simulation::ObjectFlags::Selected | game::simulation::ObjectFlags::SettlerGoal);
        ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(obj, 28))(obj, settler->id);
        return;
    }

    default:
        break;
    }

    /* the default (0x45CC01) */
    if (settler->HasNoFlag(game::simulation::ObjectFlags::EventHandled)) {
        S4R_Trace(
            reinterpret_cast<const char *>(static_cast<uintptr_t>(0x0062C004u)), type);
        settler->RegisterForLogicUpdate(1);
    }
}

CC_THISCALL void S4R_CSoldierRole_ConvertEventIntoGoal(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler,
                                                       game::roles::RoleEvent *event)
{
    self->ConvertEventIntoGoal(settler, event);
    S4R_NO_TAIL_JUMP();
}


/* ===== 0x45B8C0: the soldier's slot 7 (the settler's attack step; the primary vtable 0x5C967C at +0x1C, shared with CSaboteurRole) ===== */

/* the mixin's secondary virtual slot 0 is not used here: 0x47D3B0 (CWarriorBehavior::Accepts, thiscall on the mixin, two arguments:
   the settler and the object; ret 8; returns al) */
static bool SoldierCanHit(game::roles::CWarriorBehavior *mixin, game::simulation::ObjectBase *settler, game::simulation::ObjectBase *obj)
{
    return mixin->Accepts(settler, obj);
}

/* the mixin's step (0x47B780) with the flags 0 */
static uint32_t SoldierMixinStep(game::roles::CWarriorBehavior *mixin, game::simulation::ObjectBase *settler, uint32_t tick)
{
    return mixin->Step(settler, tick, 0u);
}

/* 0x45B860 (thiscall on the role, one argument: the settler; ret 4; returns eax). Steps, as the original:
   1. The settler's flags (read once, at the start) with 0x800000: the settler's action byte +0x46 = 10 (InPlace), the role's byte
      +5 = 8, then RegisterForLogicUpdate(8) (0x470C70) on the settler.
   2. Otherwise: the action byte +0x46 = 0; the walker (the settler's +0x54) gets its virtual slot 4 with the settler's position
      dword and (flags & 0x400000) << 6, the result is scanResult; goalValue = GoalValue(scanResult) on the settler (0x454590,
      rebuilt as MovingEntity::GoalValue); then StartSettlerStep (0x45CC70) on the role with the settler and goalValue.
   3. The eax at the ret is that of the last callee: 0x470C70's result in path 1, and 0x45CC70's in path 2, which ends with the
      same 0x470C70 call and changes no register after it. 0x470C70 stores its result at the settler's +0x30 (the logic update
      slot) as its last store, so the eax at the ret is the settler's +0x30 after the step. Returned as read there.
   Slot 7 returns this value. The caller at 0x44E8C0 overwrites eax before it reads it; the tail at 0x45BE25 (the soldier's
   vtable slot 8, 0x45BE40) passes it on to its own caller. */
uint32_t game::roles::settlers::CSoldierRole::RoleStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity *moving = static_cast<game::simulation::MovingEntity *>(settler);
    if (settler->HasFlag(game::simulation::ObjectFlags::Stunned)) {
        moving->action = game::EntityAction::InPlace;
        goalFlags = 8;
        settler->RegisterForLogicUpdate(8);
    } else {
        moving->action = game::EntityAction::None;
        const uint32_t posBits = *reinterpret_cast<const uint32_t *>(&settler->pos);
        game::movement::CWalking *walker = moving->walker;
        const uint32_t scanResult = static_cast<uint32_t>(walker->CallScan(
            static_cast<int>(posBits), static_cast<int>(settler->HasFlag(game::simulation::ObjectFlags::Bit22) ? 0x10000000u : 0u)));
        const uint32_t goalValue = moving->GoalValue(scanResult);
        StartSettlerStep(settler, goalValue);
    }
    return static_cast<uint32_t>(settler->LogicUpdateSlot());
}

CC_THISCALL uint32_t S4R_CSoldierRole_RoleStep(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler)
{
    const uint32_t result = self->RoleStep(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the game clock's random step (the clock object at the pointer 0xA32A04: the seed at +0x4C, the counter at +0x50): the counter
   goes up by one, then the seed becomes seed * 0x6C078965 + 1; returns the new seed */
static uint32_t ClockRandomStep()
{
    uint8_t *clock = reinterpret_cast<uint8_t *>(game::states::game::CStateGame::Current());
    uint32_t *seed = reinterpret_cast<uint32_t *>(clock + 0x4C);
    uint32_t *counter = reinterpret_cast<uint32_t *>(clock + 0x50);
    *counter = *counter + 1u;
    *seed = *seed * 0x6C078965u + 1u;
    return *seed;
}

/* the settler's cell in the map (the position: x low word, y high word; the width at 0x6829A8) */
static int32_t SoldierCellOf(uint32_t pos)
{
    const int32_t width = game::map::Landscape::Get().Size();
    return (static_cast<int32_t>(pos) >> 16) * width + static_cast<int32_t>(pos & 0xFFFFu);
}

/* the damage scale of an attack: the team table (0x8076DC by player) decides whether the base is the table at 0x7964F8 (same team)
   or at 0x7964FC (other teams); each player's record is 0x1128 bytes. The cell's race is the low nibble of the dword 0 of the
   record of the cell's tile word (the record table at 0x9040F8, 20 bytes each). Returns the base value. */
static int32_t SoldierBaseDamage(const game::simulation::ObjectBase *settler)
{
    const uint16_t *posGrid = game::map::Landscape::Get().TerritoryIndex();
    const uint16_t tile = posGrid[SoldierCellOf(*reinterpret_cast<const uint32_t *>(&settler->pos))];
    const uint32_t cellRace = game::map::TileRecord::At(tile).OwningPlayer();
    const uint32_t player = settler->Player();
    const uint32_t offset = 0x1128u * player;
    if (game::CPlayerManager::Team(static_cast<int>(player)) == game::CPlayerManager::Team(static_cast<int>(cellRace)))
        return static_cast<int32_t>(game::statistics::CStatistic::DamageScaleAt(offset));
    return static_cast<int32_t>(game::statistics::CStatistic::DamageScaleAt(offset + 4u));
}

/* 0x45B8C0 (slot 7, thiscall, one argument: the settler; ret 4; returns eax). Steps, as the original (the state of the role is
   the byte +4 read at the start):
   A. State 0x10 (the target): the target is the object of the word +0x22 (CObjectList); it must exist and have the flags
      0x2000000 and 0x30000. Then the damage: the base (SoldierBaseDamage) times the byte 3 of the role's goalEntry (the original
      does not check goalEntry for null), rounded: (v + 127) >> 8, and +1 when that is 0. When the settler's flag 0x100000 is set,
      the config dword at +8 of the object at 0x5D78A4 scales it again ((c * v + 127) >> 8, added). When the role's byte 0x2D has
      bit 8, one random step: the table at 0x731D7C (by the settler's race) times v, plus 0x100 when the new seed's byte 2 is
      below the product's low byte, then >> 8 added to v.
      Then: when the target's player is the local player (0x7D2080), the alert slots (0x7792F8) get the target's position. The
      target's virtual slot 7 (NotifyWithValue) gets (v, the settler's player). The settler's type (word +0xC) decides:
      - types 0x3D..0x3F: the spiral walk (NeighbourWalk::Step, end = the word at 0x66E5CE, base = the target's position, index 0).
        Values: v100 = (table 0x629FC0 by type * dmg) / 100 and v200 = (...) / 200. For each cell the object id is the word
        at 0x681E08; when the id is above 0 and CObjectList::KindOneIdOrZero(id) gives a non-zero object id k: when k is not
        the target's id, the object k must pass 0x47D3B0 (settler, object) and its distance (HexDistance of its position minus
        the target's) decides the value: 1 when (distance - 1) >= 2, else 0; the object's virtual slot 7 gets (value, the
        settler's player). Then the walk goes on.
      - types 0x29..0x2B: when the target's flag 0x800000 is clear and the target's class (flags & 0xF) is in the mask (0xC for
        race 3, else 0x3C), one random step: when the new seed's high word is below the table 0x731CCC by type, a second step
        and the manager's virtual slot 3 (of the object at +0x20 of the global at 0xA32A28) gets (1, 0x14 + (rnd & 0xF), the
        target's id, 0, 0x800000); when that returns true the target gets the flag 0x800000.
   B. State 0x22: the object of word +0x22 must exist with flag 0x2000000. The type table value (byte 7 of the entry at 0x72E148
      by race * 70 + type, 44 bytes each) times the cell's base damage, rounded as in A; the object's virtual slot 6 (AddHealth)
      gets it. Then the role's byte +0x49 goes down by one when it is not 0.
   C. The tail (0x45BC5E): when the role's pendingJob is not 0: it is cleared, the virtual slot 10 runs with the settler, and when the
      state is not 0x1B that result is returned. Then the tick block: for types 0x23..0x25, when the game tick (the dword at the
      CGameType at 0xA326C0) is not below lastRechargeTick + the delay dword at 0x731E08: lastRechargeTick = tick, and the byte +0x49 goes up by one
      while it is below the dword at 0x731E18. Then: when the settler's flags have 0xC00000, 0x45B860 (the role, settler) returns;
      else 0x47B780 (the mixin, settler, tick, 0) returns.
   The value returned is eax of the last call (the tail's). The EH frame of the original is not used (none in this function). */
uint32_t game::roles::settlers::CSoldierRole::Slot7(game::simulation::ObjectBase *settler)
{
    const uint8_t stateByte = static_cast<uint8_t>(state);

    if (stateByte == 0x10) {
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[taskObjectId];
        if (target != nullptr && target->HasFlag(game::simulation::ObjectFlags::Bit25) && target->HasFlag(game::simulation::ObjectFlags::Bit16 | game::simulation::ObjectFlags::Bit17)) {
            const uint8_t *goalEntryBytes = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(goalEntry));
            const uint32_t damageFactor = goalEntryBytes[3];
            const uint32_t settlerPlayer = settler->Player();

            /* the damage (the base times damageFactor, rounded, +1 when zero) */
            int32_t dmg = SoldierBaseDamage(settler) * static_cast<int32_t>(damageFactor);
            dmg = (dmg + 0x7F) >> 8;
            if (dmg == 0)
                dmg += 1;
            if (settler->HasFlag(game::simulation::ObjectFlags::SettlerTask)) {
                const int32_t factor = ::config::ConfigVariables::Value(::config::ConfigVariable::MAGIC_BloodlustDmgIncrease256);
                dmg += (factor * dmg + 0x7F) >> 8;
            }
            if ((reinterpret_cast<const uint8_t *>(this)[0x2D] & 0x08) != 0) {
                const uint32_t race = static_cast<uint32_t>(settler->Race());
                int32_t scaledProduct = static_cast<int32_t>(RaceDamageScale(race)) * dmg;
                const uint32_t seed = ClockRandomStep();
                const uint32_t randomByte = (seed >> 16) & 0xFFu;
                if (randomByte < (static_cast<uint32_t>(scaledProduct) & 0xFFu))
                    scaledProduct += 0x100;
                dmg += scaledProduct >> 8;
            }

            /* the alert of the local player's target, the target's notify */
            if (static_cast<uint32_t>(target->Player()) == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer())) {
                const uint32_t targetPos = *reinterpret_cast<const uint32_t *>(&target->pos);
                game::AlertSlots::Instance()
                    .Add(static_cast<int32_t>(targetPos & 0xFFFFu), static_cast<int32_t>(targetPos) >> 16);
            }
            target->CallNotifyWithValue(static_cast<uint32_t>(dmg), settlerPlayer);

            const uint32_t targetPos = *reinterpret_cast<const uint32_t *>(&target->pos);
            const int32_t targetX = static_cast<int32_t>(targetPos & 0xFFFFu);
            const int32_t targetY = static_cast<int32_t>(targetPos) >> 16;
            const uint32_t targetId = target->id;
            const uint32_t type = settler->type;

            if (type - 0x3Du <= 2u) {
                /* types 0x3D..0x3F: the spiral walk over the target's neighbours */
                const int32_t spiralScale = static_cast<int32_t>(SpiralWalkScale(type));
                const int32_t product = spiralScale * dmg;
                const int32_t values[2] = {product / 100, product / 200};
                const int32_t width = game::map::Landscape::Get().Size();
                const uint16_t *objectIds = game::map::Landscape::Get().CellWords();
                game::map::NeighbourWalk walk = {0, targetX, targetY, static_cast<int32_t>(game::roles::settlers::CSoldierRole::NeighbourWalkLimit())};
                int32_t cellX = 0;
                int32_t cellY = 0;
                while (walk.Step(&cellX, &cellY)) {
                    const uint16_t id = objectIds[cellY * width + cellX];
                    if (id == 0)
                        continue;
                    const uint32_t kindOneId = game::simulation::CObjectList::KindOneIdOrZero(id);
                    if (kindOneId == 0 || kindOneId == targetId)
                        continue;
                    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[kindOneId];
                    if (!SoldierCanHit(&mixin, settler, obj))
                        continue;
                    const uint32_t objPos = *reinterpret_cast<const uint32_t *>(&obj->pos);
                    const int32_t dy = (static_cast<int32_t>(objPos) >> 16) - targetY;
                    const int32_t dx = static_cast<int32_t>(objPos & 0xFFFFu) - targetX;
                    const int32_t distance = game::map::HexDistance(dx, dy);
                    const uint32_t index = (distance - 1 >= 2) ? 1u : 0u;
                    obj->CallNotifyWithValue(static_cast<uint32_t>(values[index]), settlerPlayer);
                }
            } else if (type - 0x29u <= 2u) {
                /* types 0x29..0x2B: the flag 0x800000 and the random chance */
                if (target->HasNoFlag(game::simulation::ObjectFlags::Stunned)) {
                    const uint32_t targetRace = target->playerAndRace & 0x0Fu;
                    const uint32_t mask = (targetRace == 3u) ? 0x0Cu : 0x3Cu;
                    if ((mask & (1u << static_cast<uint32_t>(target->FlagClass()))) != 0) {
                        const uint32_t seed1 = ClockRandomStep();
                        if ((seed1 >> 16) < TypeChanceThreshold(type)) {
                            const uint32_t seed2 = ClockRandomStep();
                            const uint32_t value = 0x14u + ((seed2 >> 16) & 0x0Fu);
                            uint8_t *manager = reinterpret_cast<uint8_t *>(static_cast<void *>(game::simulation::CLogic::Current())) ;
                            void *object = *reinterpret_cast<void **>(manager + 0x20);
                            const uint8_t hit = ((uint8_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))
                                                     VFUNC(object, 3))(object, 1u, value, targetId, 0u, 0x800000u);
                            if (hit != 0)
                                target->AddFlag(game::simulation::ObjectFlags::Stunned);
                        }
                    }
                }
            }
        }
    } else if (stateByte == 0x22) {
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
        if (obj != nullptr && obj->HasFlag(game::simulation::ObjectFlags::Bit25)) {
            const uint32_t race = static_cast<uint32_t>(settler->Race());
            const uint32_t type = settler->type;
            const uint32_t index = race * 70u + type;
            const uint8_t entryByte = game::roles::SettlerTables::Instance().entries[index].damageFactor;
            int32_t dmg = SoldierBaseDamage(settler) * static_cast<int32_t>(entryByte);
            dmg = (dmg + 0x7F) >> 8;
            if (dmg == 0)
                dmg += 1;
            obj->CallAddHealthCapped(dmg);
            if (attackCharges != 0)
                attackCharges = static_cast<uint8_t>(attackCharges - 1);
        }
    }

    /* the tail (0x45BC5E) */
    if (pendingJob != 0) {
        pendingJob = 0;
        const uint32_t result = ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 10))(this, settler);
        if (static_cast<uint8_t>(state) != 0x1B)
            return result;
    }

    const uint32_t tick = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(game::CGameType::Current()));
    const uint32_t type = settler->type;
    if (type >= 0x23u && type <= 0x25u) {
        if (tick >= lastRechargeTick + game::roles::settlers::CSoldierRole::TickDelay()) {
            lastRechargeTick = tick;
            if (static_cast<int32_t>(attackCharges) < static_cast<int32_t>(game::roles::settlers::CSoldierRole::AttackChargesLimit()))
                attackCharges = static_cast<uint8_t>(attackCharges + 1);
        }
    }
    if (settler->HasFlag(game::simulation::ObjectFlags::Bit22 | game::simulation::ObjectFlags::Stunned))
        return RoleStep(settler);
    return SoldierMixinStep(&mixin, settler, *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(game::CGameType::Current())));
}

CC_THISCALL uint32_t S4R_CSoldierRole_Slot7(game::roles::settlers::CSoldierRole *self, game::simulation::ObjectBase *settler)
{
    uint32_t result = self->Slot7(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}
