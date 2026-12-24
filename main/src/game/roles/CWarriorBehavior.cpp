/**
 * @file CWarriorBehavior.cpp
 * @brief CWarriorBehavior (RTTI, vtable 0x5CC704), the warrior-behaviour mixin embedded in the soldier at +0x30
 * @details
 *   `src/game/roles/CWarriorBehavior.cpp` (with `CWarriorBehavior.hpp`)
 *   Construct (0x47B320: the mixin's vtable 0x5CC704, the record table 0x778A68 at +4, the fields +8 to +0x14 cleared;
 *   hooked). Init (0x47B350: the virtual slot 0, three arguments, ret 0xC; hooked). Step (0x47B780; hooked). Original: 0x47CE60
 *   (the second far search) and the mixin's slots 1 to 4
 *   (the soldier's overrides 0x45CD60, 0x45CFB0, 0x45CD90, 0x45CF80 and the catapult and warship ones; see
 *   `docs/open-points.md, section 3.5`).
 */

/* CWarriorBehavior.cpp - CWarriorBehavior (CWarriorBehavior.hpp): 0x47B320 (the constructor), 0x47B350 (Init), 0x47B780 (Step). */
#include "s4.h"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/map/HexDistance.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/CTiling.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/CCatapultMixin.hpp"
#include "game/objects/CVehicle.hpp"
#include "game/movement/WalkTables.hpp"
#include "util/SoldierWatch.hpp"

using game::simulation::SettlerKind;

/* the record table: 100-byte records, one per warrior state (Init indexes it with state * 100) */
#define WARRIOR_RECORD_TABLE    0x00778A68
#define WARRIOR_RECORD_SIZE     100
/* the vtable of the mixin itself (RTTI CWarriorBehavior) */
#define WARRIOR_BEHAVIOR_VTABLE 0x005CC704
/* the offset of the notify object (its class is not known) in the object: its vtable slot 2 receives the state */
#define OBJECT_NOTIFY_OFFSET    0x54
#define NOTIFY_SLOT             2

namespace game {
namespace roles {

namespace {

/* the kind (word +0x0C) minus 0x23 indexes this table (0 to 0x1C); the value is a case of kCaseState (6 = no case) */
const uint8_t kKindCase[0x1D] = {
    0, 0, 0, 1, 1, 1, 2, 2, 2, 6, 6, 3, 6, 6, 6, 6, 6, 6, 6, 4, 6, 6, 6, 6, 6, 6, 5, 5, 5,
};
/* the state of each case 0 to 5 (case 6 keeps the state of the object) */
const uint32_t kCaseState[6] = { 0xF, 0x10, 0x11, 0x13, 0x12, 0x14 };

}

/* 0x47B320 (thiscall, no arguments; ret 0; returns this) */
CWarriorBehavior *CWarriorBehavior::Construct()
{
    mode = 0;
    stateFlags = 0;
    enemyId = 0;
    target = 0;
    flags = 0;
    searchTick = 0;
    record = reinterpret_cast<uint8_t *>(WARRIOR_RECORD_TABLE);
    vtable = reinterpret_cast<void *>(WARRIOR_BEHAVIOR_VTABLE);
    return this;
}

/* 0x47B350 (thiscall, three arguments: the object, the target, the flags; ret 0xC). Steps, as the original:
   1. The state: the object's state nibble (field +0x14 & 0xF). When that is 4 or the kind (word +0x0C) is 0x2E, and the kind
      is in 0x23..0x3F, the kind maps to a case through kKindCase; cases 0 to 5 give kCaseState, case 6 keeps the nibble.
   2. The record: +4 = the table 0x778A68 + state * 100.
   3. The target (+0x0C): the second argument when the flags have bits 0x700000, else -1.
   4. The flags (+0x10): the owner's high nibble (byte +0x20 >> 4) or the flags with their low nibble cleared.
   5. The mode (+0x08) from the bits 0x700000 of the flags: 0x100000 -> 1, 0x200000 and 0x300000 -> 4, 0x500000 -> 6,
      0x600000 -> 7, 0x700000 -> 5 (the special case below), otherwise 0.
   6. Special mode 5: the low word of the target goes to +0x0A, +0x0C and +0x14 are zeroed, +9 is zeroed, and the function
      returns without a notify.
   7. Otherwise: +0x09 = 0, +0x0A = 0, +0x14 = 0; then the object's notify object (at +0x54) receives the state through its
      vtable slot 2 (thiscall, the target and the value (flags & 0x1060) | 0x2000, callee ret 8). */
void CWarriorBehavior::Init(game::simulation::ObjectBase *obj, int target, unsigned flags)
{
    util::SoldierWatchRegister(obj); /* TEST ONLY: debug watch, active only with S4REBUILD_WATCH=1 */
    unsigned state = obj->FlagClass();
    unsigned kind = obj->type;
    if (state == 4 || kind == static_cast<unsigned>(SettlerKind::Saboteur)) {
        unsigned k = kind - static_cast<unsigned>(SettlerKind::Medic_01);
        if (k < sizeof(kKindCase) / sizeof(kKindCase[0])) {
            unsigned caseNo = kKindCase[k];
            if (caseNo < 6)
                state = kCaseState[caseNo];
        }
    }

    record = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(WARRIOR_RECORD_TABLE)) + state * WARRIOR_RECORD_SIZE;
    this->target = (flags & 0x700000) ? target : -1;

    uint32_t combined = (obj->Player()) | (flags & 0xFFFFFFF0u);
    this->flags = combined;

    uint32_t bits = combined & 0x700000;
    uint8_t mode = 0;
    if (bits > 0x500000) {
        if (bits == 0x600000) {
            mode = 7;
        } else if (bits == 0x700000) {
            /* the special mode: the target's low word, no notify */
            this->mode = 5;
            stateFlags = 0;
            enemyId = static_cast<uint16_t>(target);
            this->target = 0;
            searchTick = 0;
            return;
        }
    } else if (bits == 0x500000) {
        mode = 6;
    } else if (bits == 0x100000) {
        mode = 1;
    } else if (bits == 0x200000 || bits == 0x300000) {
        mode = 4;
    }

    this->mode = mode;
    stateFlags = 0;
    enemyId = 0;
    searchTick = 0;

    void *notify = *reinterpret_cast<void **>(reinterpret_cast<char *>(obj) + OBJECT_NOTIFY_OFFSET);
    uint32_t value = (combined & 0x1060u) | 0x2000u;
    ((void (CC_THISCALL *)(void *, int, uint32_t))VFUNC(notify, NOTIFY_SLOT))(notify, this->target, value);
}

/* 0x47D3B0 (thiscall on the mixin, two stack arguments: the settler and the entry object; ret 8; returns al). Steps, as the original:
   1. The search mask of the settler's player (game::ai::AIMaskTables::SearchMasks(), by the player) must contain the bit (1 << entry player) >> 1.
      Player 0 gives the bit 0, so it never passes.
   2. An entry of type 1 and kind 0x40 passes when its flag Bit25 is set; nothing else is tested.
   3. Else: the entry's class nibble (flags & 0xF) and the flags of the entry with its bits 0x2030100 cleared give the mask
      (1 << nibble) | (~flags & 0x2030100). A zero nibble passes only for kind 1. Bit27 of the entry's flags refuses.
   4. Passes when the mixin's record (+4) has no bit of that mask in its dword at +0x14. */
bool CWarriorBehavior::Accepts(game::simulation::ObjectBase *settler, game::simulation::ObjectBase *entry)
{
    const uint32_t recordMask = *reinterpret_cast<const uint32_t *>(record + 0x14);
    const uint32_t playerBit = (1u << entry->Player()) >> 1;
    if ((game::ai::AIMaskTables::SearchMasks()[settler->Player()] & playerBit) == 0)
        return false;
    return EntryPasses(entry, recordMask);
}

/* 0x47B630 (cdecl core, two stack arguments; plain ret; returns al): the entry test of Accepts, with the record mask as argument */
bool CWarriorBehavior::EntryPasses(const game::simulation::ObjectBase *entry, uint32_t recordMask)
{
    if (entry->type == 1 && static_cast<uint8_t>(entry->kind) == 0x40)
        return entry->HasFlag(game::simulation::ObjectFlags::Bit25);

    const uint32_t entryFlags = game::simulation::Bits(entry->flags);
    const uint32_t nibble = entryFlags & 0xFu;
    if (nibble == 0 && static_cast<uint8_t>(entry->kind) != 1)
        return false;
    if ((entryFlags & 0x8000000u) != 0)
        return false;
    const uint32_t mask = (1u << nibble) | (~entryFlags & 0x2030100u);
    return (recordMask & mask) == 0;
}

/* 0x47B570 (thiscall on the mixin, two stack arguments: the settler, the target id; ret 8; returns al). Steps, as the original:
   1. A zero id fails. The entry is the object of the id (CObjectList).
   2. The settler's search mask (game::ai::AIMaskTables::SearchMasks() by the settler's player) must hold the entry's player bit (1 << p) >> 1.
   3. EntryPasses(entry, the record mask at record +0x14) must pass.
   4. The hex distance of the entry from the settler (dx = entry x - settler x, dy = entry y - settler y, HexDistance) must be
      at most record +0x20 plus one when the entry's kind is 4, and at least record +0x1C. */
bool CWarriorBehavior::InReach(game::simulation::ObjectBase *settler, uint32_t targetId)
{
    if (targetId == 0)
        return false;
    const Record *rec = reinterpret_cast<const Record *>(record);
    game::simulation::ObjectBase *entry = game::simulation::CObjectList::Instance()[targetId];
    const uint32_t entryPlayerBit = (1u << entry->Player()) >> 1;
    if ((game::ai::AIMaskTables::SearchMasks()[settler->Player()] & entryPlayerBit) == 0)
        return false;
    if (!EntryPasses(entry, *reinterpret_cast<const uint32_t *>(record + 0x14)))
        return false;

    const int dx = static_cast<int>(entry->pos.X()) - static_cast<int>(settler->pos.X());
    const int dy = entry->pos.Y() - settler->pos.Y();
    const int distance = game::map::HexDistance(dx, dy);
    const int maxDistance = rec->range20 + (static_cast<uint8_t>(entry->kind) == 4 ? 1 : 0);
    return distance <= maxDistance && distance >= rec->level1C;
}

/* 0x47B510 (stdcall, one stack argument; ret 4; returns al as a bool). Steps, as the original:
   the block of the object's position is (x >> 4) + ((y >> 4) << 6), signed y; the block byte at 0x832829 + 2 * index is ANDed
   with the low byte of the search mask of the object's player (0x807724 + 4 * player), and the result is non-zero. */
bool CWarriorBehavior::BlockFlagForPlayer(const game::simulation::ObjectBase *obj)
{
    const uint32_t index = static_cast<uint32_t>(obj->pos.BlockX()) + (static_cast<uint32_t>(obj->pos.BlockY()) << 6);
    const uint8_t blockByte = game::map::CTiling::BlockFlagByte(index * 2u);
    const uint8_t playerMask = static_cast<uint8_t>(game::ai::AIMaskTables::SearchMasks()[obj->Player()]);
    return (blockByte & playerMask) != 0;
}

/* 0x47B4C0 (stdcall, one stack argument; ret 4; returns al as a bool). Steps, as the original: the block is
   BlockX + (BlockY << 6); the nine-short cell at 0x820324 + 18 * block gives word 0 (the influence) minus the word at the
   team of the object's player (team table 0x8076DC, indexed by the high nibble of the object's player byte); the result is
   (difference > 0) as signed. */
bool CWarriorBehavior::BlockInfluenceAboveTeam(const game::simulation::ObjectBase *obj)
{
    const uint32_t block = static_cast<uint32_t>(obj->pos.BlockX()) + (static_cast<uint32_t>(obj->pos.BlockY()) << 6);
    const uint32_t cell = block * 9u;
    const uint32_t team = static_cast<uint32_t>(game::CPlayerManager::Team(static_cast<int>(obj->Player())));
    const int32_t own = static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[cell]);
    const int32_t other = static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[cell + team]);
    return own - other > 0;
}

}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::CWarriorBehavior *S4R_CWarriorBehavior_Construct(game::roles::CWarriorBehavior *self)
{
    return self->Construct();
}

/* hook entry: 0x47B570 (thiscall on the mixin, two stack arguments; ret 8) */
CC_THISCALL bool S4R_CWarriorBehavior_InReach(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              uint32_t targetId)
{
    const bool reach = self->InReach(settler, targetId);
    S4R_NO_TAIL_JUMP();
    return reach;
}

/* hook entry: 0x47B510 (stdcall, one stack argument; ret 4) */
CC_STDCALL bool S4R_CWarriorBehavior_BlockFlagForPlayer(const game::simulation::ObjectBase *obj)
{
    const bool flagged = game::roles::CWarriorBehavior::BlockFlagForPlayer(obj);
    S4R_NO_TAIL_JUMP();
    return flagged;
}

/* hook entry: 0x47B4C0 (stdcall, one stack argument; ret 4) */
CC_STDCALL bool S4R_CWarriorBehavior_BlockInfluenceAboveTeam(const game::simulation::ObjectBase *obj)
{
    const bool above = game::roles::CWarriorBehavior::BlockInfluenceAboveTeam(obj);
    S4R_NO_TAIL_JUMP();
    return above;
}

/* hook entry: 0x47D3B0 (thiscall on the mixin, two stack arguments; ret 8) */
CC_THISCALL bool S4R_CWarriorBehavior_Accepts(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              game::simulation::ObjectBase *entry)
{
    const bool accepted = self->Accepts(settler, entry);
    S4R_NO_TAIL_JUMP();
    return accepted;
}

/* hook entry: 0x47B350 (thiscall, three arguments; ret 0xC) */
CC_THISCALL void S4R_CWarriorBehavior_Init(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *obj,
                                           int target, unsigned flags)
{
    self->Init(obj, target, flags);
    S4R_NO_TAIL_JUMP();
}

/* 0x47B780 (see CWarriorBehavior.hpp). The handlers of the record are called with the mixin as this, the mixin's own slots 1 to 4
   through its vtable. Every path returns the eax of the last call it made. The settler is a MovingEntity (its walker is at +0x54;
   the walker's slot 11 gives its goal, -1 for none, and slot 2 sets it). */
uint32_t game::roles::CWarriorBehavior::Step(game::simulation::ObjectBase *settler, uint32_t tick, uint32_t stepFlags)
{
    using ObjectSlotFn = uint32_t(CC_THISCALL *)(CWarriorBehavior *, game::simulation::ObjectBase *);
    using EngageSlotFn = uint32_t(CC_THISCALL *)(CWarriorBehavior *, game::simulation::ObjectBase *, uint32_t, uint32_t);
    using SecondSearchFn = int32_t(CC_THISCALL *)(CWarriorBehavior *, game::simulation::ObjectBase *, uint32_t *);
    using WalkerGoalFn = uint32_t(CC_THISCALL *)(game::movement::CWalking *);
    using WalkerSetGoalFn = uint32_t(CC_THISCALL *)(game::movement::CWalking *, int, uint32_t);

    /* read again at each use, as the original does: a handler or slot may change the record */
    auto rec = [this]() { return reinterpret_cast<const Record *>(record); };
    auto slot1 = [&]() { return reinterpret_cast<ObjectSlotFn>(VFUNC(this, 1))(this, settler); };
    auto slot2 = [&]() { return reinterpret_cast<ObjectSlotFn>(VFUNC(this, 2))(this, settler); };
    auto engage = [&](uint32_t enemy) {
        return reinterpret_cast<EngageSlotFn>(VFUNC(this, 3))(this, settler, enemy, rec()->engageArg);
    };
    auto walker = [&]() { return static_cast<game::simulation::MovingEntity *>(settler)->walker; };
    auto walkerGoal = [&]() {
        game::movement::CWalking *const w = walker();
        return reinterpret_cast<WalkerGoalFn>(VFUNC(w, 11))(w);
    };
    auto sendWalker = [&]() {
        game::movement::CWalking *const w = walker();
        return reinterpret_cast<WalkerSetGoalFn>(VFUNC(w, 2))(w, target, (flags & 0x1060u) | 0x2000u);
    };
    /* the near search: a found enemy (above 0) is engaged and true is returned */
    auto searchNear = [&](uint32_t &result) {
        const int32_t found = rec()->findNear(this, settler);
        if (found <= 0)
            return false;
        enemyId = static_cast<uint16_t>(found);
        result = engage(static_cast<uint32_t>(found));
        return true;
    };

    uint32_t result = 0;
    switch (mode) {
    case 0:
    case 1: {
        bool search = tick >= searchTick;
        if (!search && enemyId != 0) {
            if ((stepFlags & 0x10u) != 0) {
                stateFlags &= static_cast<uint8_t>(~kFarEnemy);
            } else {
                const uint32_t enemy = enemyId;
                if (rec()->keepsTarget(this, settler, enemy) != 0) {
                    stateFlags &= static_cast<uint8_t>(~kFarEnemy);
                    return engage(enemy);
                }
                search = (stateFlags & kFarEnemy) == 0;
            }
        }
        if (search) {
            stateFlags &= static_cast<uint8_t>(~kFarEnemy);
            searchTick = tick + 30;
            if (rec()->canSearch(this, settler) != 0 && (stepFlags & 0x10u) == 0) {
                if (searchNear(result))
                    return result;
                /* the original passes its own settler argument slot as the out position */
                uint32_t position = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(settler));
                int32_t found = rec()->findFar(this, settler, &position);
                if (found == 0 && rec()->level1C > 1)
                    found = reinterpret_cast<SecondSearchFn>(static_cast<uintptr_t>(0x0047CE60u))(this, settler, &position);
                if (found > 0) {
                    stateFlags |= kFarEnemy;
                    enemyId = static_cast<uint16_t>(found);
                    const int32_t distance = reinterpret_cast<game::simulation::CCatapultMixin *>(this)->SendWalkerToTarget(
                        static_cast<game::simulation::CVehicle *>(settler), position);
                    if (distance <= 8)
                        searchTick = tick + static_cast<uint32_t>(distance) * 4u - 4u;
                }
            }
        }
        if ((stateFlags & kFarEnemy) == 0 && enemyId != 0) {
            const uint32_t previous = static_cast<uint32_t>(target);
            enemyId = 0;
            if (previous != walkerGoal())
                sendWalker();
        }
        result = slot1();
        if ((result & 0x70u) == 0 || target == -1)
            return result;
        const uint32_t destination = static_cast<uint32_t>(target);
        result = walkerGoal();
        if (destination != result)
            return sendWalker();
        mode = 8;
        return result;
    }
    case 4:
        result = slot1();
        if ((result & 0x70u) != 0)
            mode = 8;
        return result;
    case 6:
        if (tick < searchTick) {
            const uint32_t enemy = enemyId;
            if (enemy == 0)
                return slot1();
            if (InReach(settler, enemy))
                return engage(enemy);
        }
        searchTick = tick + 30;
        if (rec()->canSearch(this, settler) != 0 && searchNear(result))
            return result;
        enemyId = 0;
        return slot1();
    case 7: {
        if (rec()->canSearch(this, settler) != 0 && searchNear(result))
            return result;
        if (target > 0) {
            const game::simulation::ObjectBase *const followed = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(target)];
            const uint32_t entryFlags = game::simulation::Bits(followed->flags);
            result = entryFlags;
            if ((entryFlags & 0x2000000u) != 0) {
                const uint32_t followedPos = static_cast<uint32_t>(static_cast<int>(followed->pos));
                const uint32_t ownPos = static_cast<uint32_t>(static_cast<int>(settler->pos));
                const int dx = static_cast<int>(ownPos & 0xFFFFu) - static_cast<int>(followedPos & 0xFFFFu);
                const int dy = (static_cast<int32_t>(ownPos) >> 16) - (static_cast<int32_t>(followedPos) >> 16);
                const int distance = game::map::HexDistance(dx, dy);
                /* the record of the followed object's class nibble, used as a state index */
                const Record *const followedRec = reinterpret_cast<const Record *>(static_cast<uintptr_t>(WARRIOR_RECORD_TABLE))
                                                  + (entryFlags & 0xFu);
                if (distance > followedRec->range18 + rec()->range18 + 1) {
                    reinterpret_cast<game::simulation::CCatapultMixin *>(this)->SendWalkerToTarget(
                        static_cast<game::simulation::CVehicle *>(settler), followedPos);
                    return slot1();
                }
                return slot2();
            }
        } else {
            result = static_cast<uint32_t>(target);
        }
        target = -1;
        mode = 8;
        return result;
    }
    default:
        mode = 0;
        return reinterpret_cast<ObjectSlotFn>(VFUNC(this, 4))(this, settler);
    }
}

uint32_t CC_THISCALL S4R_CWarriorBehavior_Step(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              uint32_t tick, uint32_t stepFlags)
{
    const uint32_t result = self->Step(settler, tick, stepFlags);
    S4R_NO_TAIL_JUMP();
    return result;
}
