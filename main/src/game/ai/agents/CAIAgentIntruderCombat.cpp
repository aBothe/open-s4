/**
 * @file CAIAgentIntruderCombat.cpp
 * @brief CAIAgentIntruderCombat
 * @details
 *   `src/game/ai/CAIAgentIntruderCombat.cpp` (with `CAIAgentIntruderCombat.hpp`)
 *   the intruder combat agent (vtable 0x5F5D58), built by 0x512650 with the name "intruder combat" (owner +0x24). Rebuilt: the constructor (0x505A60), the deleting destructor (0x505A80), the body (0x505AA0), the tick (slot 1, 0x505AB0: the owner's intruder task force at +0x964; returns 0), SendToFreePlace (0x505BE0), NextScan (0x505C70: the kind index at +0x28 and the kind table 0x65E760) and ScanKind (0x505CA0: the iterator 0x509A40 and 0x509A90, the nearest slot and attack group search, the update of the target). Load and Save are the base's. Still original, the owner-side calls: 0x5082F0, 0x5082E0, 0x51DD10, 0x5085F0, 0x5080A0, 0x508400, 0x514870 (the slot list's add), 0x5084E0, 0x509A40 and 0x509A90 (the scan's iterator), 0x51DA40, 0x508AB0, 0x5084C0, 0x510460 (the owner's notify), and the owner's list calls; the iterator's own class is not rebuilt (its size is taken as 0x14 bytes, the room of the frame). Checked (2026-12-10): build, checkrets (1210 hooks, 0 mismatches); the Romans 1 seed trace identical with the four hooks left out (84 of 84 lines, 60 s of play, tick 840 reached); temporary hit logs (removed again): the tick ran 23 times, NextScan and ScanKind 69 times each, the counter was 0 every time, so the entry path, the scan's in-range branch, the target update and SendToFreePlace were not reached in Romans 1; Vikings 1 (60 s) gave the same counts. Mutation: not run, the paths that a change would show are not reached in these runs (the seed cannot see the scan: its iterator is empty). Menu run into Romans 1 (menu.ps1 -Mission romans1): 1210 of 1210 installed, roman01.map loaded, no exception line; random-map.ps1 went through.
 */

/*
 * CAIAgentIntruderCombat.cpp - CAIAgentIntruderCombat (CAIAgentIntruderCombat.hpp), the intruder combat agent (vtable
 * 0x5F5D58). Rebuilt: the constructor (0x505A60), the deleting destructor (0x505A80), the body (0x505AA0, a jump to the
 * base body), the tick (slot 1, 0x505AB0), SendToFreePlace (0x505BE0), NextScan (0x505C70) and ScanKind (0x505CA0).
 * Load and Save are the base's (CAIAgent.cpp).
 *
 * The owner-side calls stay original (listed at their FUN_ macros below). The owner is the sector AI; the agent works on its task
 * force `intruders` (+0x964), whose members are paired with intruding units through CAITaskForceMember::pairedId.
 */
#include "game/PlayerTeams.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "s4.h"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/Landscape.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentIntruderCombat.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentIntruderCombat;

static const char *IntruderName() { return "intruder combat"; } /* 'intruder combat' */
/* six kinds (0x2E, 0x30, 0x31, 0x2F, 0x32, 0x2D), read by NextScan */
static const uint32_t *IntruderKindTable()
{
    static constexpr uint32_t kinds[6] = {46, 48, 49, 47, 50, 45}; /* 0x65E760 of the original */
    return kinds;
}

#define AI_PLAYER_INDEX        0x0C    /* the player index, in the player's data object */

/* the original's functions called by the rebuilt code (not rebuilt; the argument order is the stack order of the call) */

#include "game/ai/agents/SAIIntruderIterator.hpp"

using game::ai::agents::SAIIntruderIterator;
using game::ai::taskforce::CAITaskForceMember;

/* a field of an object at a byte offset (the owner and the player's data are not rebuilt types) */
template <typename T>
static T &AIField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

namespace game::ai::agents {
/* 0x505A60 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable next; the owner and the field at +0x28 start at zero. */
CAIAgentIntruderCombat::CAIAgentIntruderCombat() : CAIAgent(IntruderName())
{
    this->owner = nullptr;
    this->kindIndex = 0;
}
} /* namespace game::ai::agents */


namespace game::ai::agents {
/* 0x505AA0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
CAIAgentIntruderCombat::~CAIAgentIntruderCombat()
{
}
} /* namespace game::ai::agents */


namespace game::ai::agents {
/* 0x505A80 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
} /* namespace game::ai::agents */


namespace game::ai::agents {
/* 0x505BE0 (ret 4): sends the object 'id' to a free place near its own position (the default place of the owner, +0xF8
   and +0xFC, is used when the search finds nothing). The search 0x51DA40 looks for free places around the object's
   position with the player's bit as the mask; the place it finds is 0x508AB0 of the first result. The object is then
   placed by 0x5085F0 with the flag 0. Called by the tick for each slot without a flag. */
void CAIAgentIntruderCombat::SendToFreePlace(uint32_t id)
{
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    uint32_t playerId = owner.PlayerIndex();
    uint32_t x = owner.posX;
    int32_t y = static_cast<int32_t>(owner.posY);

    const game::map::MapPosition pos = game::ai::ObjectPackedPosition(id);
    int32_t searchOut[2] = {0, 0};
    int32_t mask = (1 << (playerId & 0x1F)) >> 1;
    S4R_AIMapCell_NearestSameCount_51DA40(searchOut, pos.X(), pos.Y(), 0x20, mask);
    if (searchOut[0] > 0) {
        uint32_t found = S4R_AIObjectTable_Dword4C_508AB0(searchOut[0]);
        x = found & 0xFFFF;
        y = static_cast<int32_t>(found) >> 16;
    }
    game::ai::PostPlaceEvent(id, static_cast<int32_t>(x), y, 0);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentIntruderCombat_SendToFreePlace(CAIAgentIntruderCombat *self, uint32_t id)
{
    self->SendToFreePlace(id);
}

namespace game::ai::agents {
/* 0x505C70 (ret 0): the next kind of the scan. The index (+0x28) counts up to 5 and wraps to 0; the kind is read from the
   table (IntruderKindTable), and the scan (ScanKind) runs with it. Its result is the number of attacks of that scan. */
uint32_t CAIAgentIntruderCombat::NextScan()
{
    uint32_t index = this->kindIndex + 1;
    this->kindIndex = index;
    if (index > 5) {
        this->kindIndex = 0;
    }
    return ScanKind(IntruderKindTable()[this->kindIndex]);
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_NextScan(CAIAgentIntruderCombat *self)
{
    return self->NextScan();
}

/* 0x509A90: thunk to SAIIntruderIterator::Next (thiscall, one stack argument; ret 4; returns al) */
uint8_t CC_THISCALL S4R_SAIIntruderIterator_Next(void *iter, uint32_t *id)
{
    const bool found = reinterpret_cast<game::ai::agents::SAIIntruderIterator *>(iter)->Next(id);
    S4R_NO_TAIL_JUMP();
    return found ? 1 : 0;
}

/* 0x509A40: thunk to SAIIntruderIterator::Init (thiscall, three stack arguments; ret 0xC; eax = the iterator) */
void *CC_THISCALL S4R_SAIIntruderIterator_Init(void *iter, uint32_t playerId, uint32_t kind, uint32_t value)
{
    void *result = reinterpret_cast<game::ai::agents::SAIIntruderIterator *>(iter)->Init(playerId, kind, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game::ai::agents {

/* the word at +0x2A of an object (the next id of the scan's list; the field is named by the kinds: nextInList of a building, word2A
   of a deco object and of a pile; the base has no name for it) */
static uint16_t ScanListNext(uint32_t id)
{
    const uint8_t *object = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[id]);
    return *reinterpret_cast<const uint16_t *>(object + 0x2A);
}

/* the candidate test of the scan (the object's flags and the cell's record low word against the value) */
static bool IsScanCandidate(uint32_t id, uint32_t value)
{
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (!object->HasFlag(game::simulation::ObjectFlags::UnderConstruction | game::simulation::ObjectFlags::Bit25))
        return false;
    if (object->HasFlag(game::simulation::ObjectFlags::Held))
        return false;
    const uint32_t packed = static_cast<uint32_t>(static_cast<int>(object->pos));
    const uint32_t x = packed & 0xFFFF;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t stride = game::map::Landscape::Get().Size();
    const uint16_t *const cellTiles = game::map::CTiling::TileIdGrid(0);
    const uint32_t tile = cellTiles[y * stride + static_cast<int32_t>(x)];
    const game::map::TileRecord &record = game::map::TileRecord::At(tile);
    return static_cast<uint32_t>(record.Sector()) == value;
}

/* 0x509A90 (thiscall, one stack argument (the id out pointer); ret 4; returns al): Next (see the header). From current the walk
   follows the list of the object (ScanListNext); a candidate ends the walk. When the list ends, the cursor takes the next dword of
   the node and its settler (CSettlers::Lookup with the kind) starts a new list; a zero dword ends the scan. */
bool SAIIntruderIterator::Next(uint32_t *id)
{
    if (current < 0) {
        *id = 0;
        return false;
    }
    uint32_t next = (current > 0) ? ScanListNext(static_cast<uint32_t>(current)) : 0u;
    for (;;) {
        while (next != 0) {
            if (IsScanCandidate(next, value)) {
                *id = next;
                current = static_cast<int32_t>(next);
                return true;
            }
            next = ScanListNext(next);
        }
        cursor += 1;
        const uint32_t nodeId = reinterpret_cast<const uint32_t *>(node)[cursor];
        if (nodeId == 0) {
            *id = 0;
            current = -1;
            return false;
        }
        next = game::simulation::CSettlers::Instance().Lookup(nodeId, kind);
    }
}

/* 0x509A40 (thiscall, three stack arguments; ret 0xC; eax = this on return): the kind and the value are stored; the node is
   the table entry of the player (0x8076DC, the entry times 32 plus 0x8078B0); its first dword decides the two fields: zero gives
   cursor 0 and current -1, otherwise cursor -1 and current 0. */
SAIIntruderIterator *SAIIntruderIterator::Init(uint32_t playerId, uint32_t kind, uint32_t value)
{
        this->kind = kind;
    this->value = value;
    const uint32_t entry = SAIIntruderIterator::PlayerNodeIndex(playerId);
    uint8_t *const nodeAddr = reinterpret_cast<uint8_t *>(::game::PlayerTeams::State().otherTeamPlayers) + entry * 32u;
    this->node = nodeAddr;
    if (*reinterpret_cast<const int32_t *>(nodeAddr) == 0) {
        this->cursor = 0;
        this->current = -1;
    } else {
        this->cursor = -1;
        this->current = 0;
    }
    return this;
}

/* 0x505CA0 (ret 4): the scan of one kind. An iterator over the units of 'kind' of the player (0x509A40 and 0x509A90) gives
   each unit 'id' with its position (0x5082E0). When the position is valid for the player (0x51DD10 >= 0):
   - the nearest unpaired slot is found (its distance 0x5080A0; the list is the slot list of the owner, +0x964);
     if a slot is paired with the unit, that slot's id is the target (that ends the loop);
   - if there is a target within 0x27 of the unit, the attack is counted and the target is updated (0x508400 gives the
     target object, whose word at +2 receives the unit's id; 0x5085F0 places the unit with flag 1);
   - otherwise, while the slot list has fewer than 10 entries, the attack groups of type 5 (with more than 5 members) are
     searched for the nearest member of type 2 (0x5084E0 gives its type and position; a member closer than 0x1E or the fifth
     member ends the group); the nearest is added to the slot list (0x514870 with mode 1) and updated as above.
   The result is the number of counted attacks. */
uint32_t CAIAgentIntruderCombat::ScanKind(uint32_t kind)
{
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    game::ai::taskforce::CAITaskForce &slots = owner.intruders.TaskForce();
    uint32_t playerId = owner.PlayerIndex();

    SAIIntruderIterator iter;
    uint32_t unitId = 0;
    uint32_t attacked = 0;
    iter.Init(playerId, kind, owner.sectorNumber);
    if (!iter.Next(&unitId))
        return 0;

    do {
        const game::map::MapPosition pos = game::ai::ObjectPackedPosition(unitId);
        int32_t x = pos.X();
        int32_t y = pos.Y();
        if (game::ai::PlayerCellCheck(playerId, static_cast<uint32_t>(x), static_cast<uint32_t>(y)) >= 0) {
            /* the nearest unpaired slot (best, bestDist); a slot paired with the unit ends the loop */
            uint32_t best = 0;
            int32_t bestDist = 0x4000;
            bool hit = false;
            uint32_t hitId = 0;
            for (CAITaskForceMember *slot = slots.childHead; slot; slot = slot->next) {
                if (slot->pairedId == 0) {
                    const game::map::MapPosition slotPos = game::ai::ObjectPackedPosition(slot->id);
                    int32_t dist = S4R_AIMapCell_Distance_5080A0(x - slotPos.X(), y - slotPos.Y());
                    if (dist < bestDist) {
                        bestDist = dist;
                        best = slot->id;
                    }
                } else if (slot->pairedId == unitId) {
                    if (slot->id != 0) {
                        hit = true;
                        hitId = slot->id;
                    }
                    break;
                }
            }

            uint32_t updateId = 0;
            bool update = false;
            if (hit) {
                updateId = hitId;
                update = true;
            } else if (best == 0 || bestDist > 0x27) {
                if (slots.childCount < 10) {
                    uint32_t groupBest = 0;
                    int32_t groupDist = 0x4000;
                    for (game::ai::taskforce::CAITaskForce *group = owner.group.lists[2]; group; group = group->listNext) {
                        if (group->subtype == 5 && group->childCount > 5) {
                            int32_t counted = 0;
                            for (CAITaskForceMember *member = group->childHead; member; member = member->next) {
                                uint32_t typeOfMember = 0;
                                int32_t mx = 0;
                                int32_t my = 0;
                                game::ai::ObjectTypePosition(member->id, &typeOfMember, &mx, &my);
                                if (typeOfMember == 2) {
                                    int32_t dist = S4R_AIMapCell_Distance_5080A0(mx - x, my - y);
                                    if (dist < groupDist) {
                                        groupDist = dist;
                                        groupBest = member->id;
                                    }
                                    counted++;
                                    if (dist < 0x1E || counted > 4)
                                        break;
                                }
                            }
                        }
                        if (groupDist <= 0x27)
                            break;
                    }
                    if (static_cast<int32_t>(groupBest) > 0) {
                        slots.AddCandidate(groupBest, 1);
                        updateId = groupBest;
                        update = true;
                    }
                }
            } else {
                attacked++;
                updateId = best;
                update = true;
            }

            if (update && updateId != 0) {
                CAITaskForceMember *target = S4R_AIObjectTable_AttachRecord(updateId, 0);
                if (target) {
                    target->pairedId = static_cast<uint16_t>(unitId);
                    game::ai::PostPlaceEvent(updateId, x, y, 1);
                }
            }
        }
    } while (iter.Next(&unitId));
    return attacked;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_ScanKind(CAIAgentIntruderCombat *self, uint32_t kind)
{
    return self->ScanKind(kind);
}

namespace game::ai::agents {
/* 0x505AB0 (ret 8): slot 1, the tick. Pass 1: each member of the slot list (the owner's task force at +0x964), from the tail, with a paired unit that is still
   valid for the player (0x5082F0) and placed (0x51DD10 >= 0) is placed by 0x5085F0 with flag 1 and skipped. Every other
   member clears its pairing (when it had one) and is added to the slot list (0x514870 with mode 2); the counter of these is
   taken. Then the counter is reduced by three scan results (NextScan, 0x505C70). Pass 2, when the counter is positive:
   every unpaired member of the slot list is sent to a free place (SendToFreePlace), and the owner is told its id and
   value (0x5084C0, then 0x510460). The result is always 0. */
uint32_t CAIAgentIntruderCombat::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    game::ai::sectors::CAINormalSectorAI &owner = *this->owner;
    uint32_t playerId = owner.PlayerIndex();
    game::ai::taskforce::CAITaskForce &slots = owner.intruders.TaskForce();

    uint32_t counter = 0;
    for (CAITaskForceMember *entry = slots.childTail; entry;) {
        CAITaskForceMember *prev = entry->prev;
        uint32_t count = entry->pairedId;
        bool handled = false;
        if (count != 0 && game::ai::ObjectFlag24Or25(count)) {
            const game::map::MapPosition pos = game::ai::ObjectPackedPosition(count);
            int32_t x = pos.X();
            int32_t y = pos.Y();
            if (game::ai::PlayerCellCheck(playerId, static_cast<uint32_t>(x), static_cast<uint32_t>(y)) >= 0) {
                game::ai::PostPlaceEvent(entry->id, x, y, 1);
                handled = true;
            }
        }
        if (!handled) {
            if (count != 0)
                entry->pairedId = 0;
            S4R_CAITaskForce_AddCandidate(&slots, entry->id, 2);
            counter++;
        }
        entry = prev;
    }

    counter -= NextScan();
    counter -= NextScan();
    counter -= NextScan();

    if (static_cast<int32_t>(counter) > 0) {
        for (CAITaskForceMember *slot = slots.childHead; slot;) {
            CAITaskForceMember *next = slot->next;
            if (slot->pairedId == 0) {
                SendToFreePlace(slot->id);
                uint32_t value = S4R_AIObjectTable_KindNibble(slot->id);
                owner.NotifyItem(slot->id, value);
            }
            slot = next;
        }
    }
    return 0;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_Tick(CAIAgentIntruderCombat *self, uint32_t now, uint32_t budget)
{
    return self->CAIAgentIntruderCombat::Tick(now, budget);
}

/* hook entry points (thin thunks; the members are called qualified) */
game::ai::agents::CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_Ctor(game::ai::agents::CAIAgentIntruderCombat *self)
{
    return ::new (static_cast<void *>(self)) CAIAgentIntruderCombat();
}
void CC_THISCALL S4R_CAIAgentIntruderCombat_DtorBody(game::ai::agents::CAIAgentIntruderCombat *self)
{
    self->game::ai::agents::CAIAgentIntruderCombat::~CAIAgentIntruderCombat();
    S4R_NO_TAIL_JUMP();
}
game::ai::agents::CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_DeletingDtor(game::ai::agents::CAIAgentIntruderCombat *self, uint32_t flags)
{
    self->game::ai::agents::CAIAgentIntruderCombat::~CAIAgentIntruderCombat();
    if (flags & 1)
        game_delete(self);
    return self;
}
