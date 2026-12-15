/**
 * @file CAIAgentIntruderCombat.cpp
 * @brief CAIAgentIntruderCombat
 * @details
 *   `src/game/ai/CAIAgentIntruderCombat.cpp` (with `CAIAgentIntruderCombat.hpp`)
 *   the intruder combat agent (vtable 0x5F5D58), built by 0x512650 with the name "intruder combat" (owner +0x24). Rebuilt: the constructor (0x505A60), the deleting destructor (0x505A80), the body (0x505AA0), the tick (slot 1, 0x505AB0: the owner's intruder entries at +0x978 and the slot list at +0x964; returns 0), SendToFreePlace (0x505BE0), NextScan (0x505C70: the kind index at +0x28 and the kind table 0x65E760) and ScanKind (0x505CA0: the iterator 0x509A40 and 0x509A90, the nearest slot and attack group search, the update of the target). Load and Save are the base's. Still original, the owner-side calls: 0x5082F0, 0x5082E0, 0x51DD10, 0x5085F0, 0x5080A0, 0x508400, 0x514870 (the slot list's add), 0x5084E0, 0x509A40 and 0x509A90 (the scan's iterator), 0x51DA40, 0x508AB0, 0x5084C0, 0x510460 (the owner's notify), and the owner's list calls; the iterator's own class is not rebuilt (its size is taken as 0x14 bytes, the room of the frame). Checked (2026-12-10): build, checkrets (1210 hooks, 0 mismatches); the Romans 1 seed trace identical with the four hooks left out (84 of 84 lines, 60 s of play, tick 840 reached); temporary hit logs (removed again): the tick ran 23 times, NextScan and ScanKind 69 times each, the counter was 0 every time, so the entry path, the scan's in-range branch, the target update and SendToFreePlace were not reached in Romans 1; Vikings 1 (60 s) gave the same counts. Mutation: not run, the paths that a change would show are not reached in these runs (the seed cannot see the scan: its iterator is empty). Menu run into Romans 1 (menu.ps1 -Mission romans1): 1210 of 1210 installed, roman01.map loaded, no exception line; random-map.ps1 went through.
 */

/*
 * CAIAgentIntruderCombat.cpp - CAIAgentIntruderCombat (CAIAgentIntruderCombat.hpp), the intruder combat agent (vtable
 * 0x5F5D58). Rebuilt: the constructor (0x505A60), the deleting destructor (0x505A80), the body (0x505AA0, a jump to the
 * base body), the tick (slot 1, 0x505AB0), SendToFreePlace (0x505BE0), NextScan (0x505C70) and ScanKind (0x505CA0).
 * Load and Save are the base's (CAIAgent.cpp).
 *
 * The owner-side calls stay original (listed at their FUN_ macros below). The owner is the player's AI object, read by
 * offset (its layout is not rebuilt yet). Two lists of the owner are used: the intruder entries (+0x978) and the slot
 * list (+0x964, the sub-object that the scan calls 0x514870 on).
 */
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentIntruderCombat.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentIntruderCombat;

#define AI_VTABLE_CAIAGENTINTRUDERCOMBAT ((const void *)0x005F5D58)
#define AI_INTRUDER_NAME                 ((const char *)0x0065E978)   /* 'intruder combat' */
#define AI_INTRUDER_KIND_TABLE           ((const uint32_t *)0x0065E760) /* six kinds (0x2E, 0x30, 0x31, 0x2F, 0x32, 0x2D), read by NextScan */

/* the owner's fields (the player's AI object; its layout is read by offset here) */
#define AI_OWNER_PLAYER_DATA   0x04    /* the player's data object: its player index is the dword at +0xC */
#define AI_PLAYER_INDEX        0x0C    /* the player index, in the player's data object */
#define AI_OWNER_SCAN_VALUE    0x104   /* the value the scan's iterator is started with (0x509A40, third argument) */
#define AI_OWNER_SLOTS         0x964   /* the slot list (SAIIntruderSlotList) that 0x514870 adds to */
#define AI_OWNER_ENTRIES       0x978   /* the head of the intruder entries (SAIIntruderEntry) */
#define AI_OWNER_GROUPS        0xCC    /* the head of the attack groups (SAIIntruderGroup) */
#define AI_OWNER_DEFAULT_X     0xF8    /* the default x of SendToFreePlace (a dword) */
#define AI_OWNER_DEFAULT_Y     0xFC    /* the default y of SendToFreePlace (a dword) */

/* the original's functions called by the rebuilt code (not rebuilt; the argument order is the stack order of the call) */
#define FUN_005082F0_IsEntry     ((bool (CC_CDECL *)(uint32_t id))0x005082F0)
#define FUN_005082E0_EntryPos    ((uint32_t (CC_CDECL *)(uint32_t id))0x005082E0)           /* packed position: x low word, y high word */
#define FUN_0051DD10_Check       ((int32_t (CC_CDECL *)(uint32_t playerId, int32_t x, int32_t y))0x0051DD10)
#define FUN_005085F0_Place       ((void (CC_CDECL *)(uint32_t id, int32_t x, int32_t y, uint32_t flag))0x005085F0)
#define FUN_005080A0_Dist        ((int32_t (CC_CDECL *)(int32_t dx, int32_t dy))0x005080A0)
#define FUN_00508400_Lookup      ((void *(CC_CDECL *)(uint32_t id, uint32_t flag))0x00508400)  /* the object of an id (0x738A4C) */
#define FUN_00514870_SlotAdd     ((void (CC_THISCALL *)(void *slots, uint32_t id, uint32_t mode))0x00514870)
#define FUN_005084E0_Member      ((void (CC_CDECL *)(uint32_t id, uint32_t *type, int32_t *x, int32_t *y))0x005084E0)
#define FUN_00509A40_IterInit    ((void (CC_THISCALL *)(void *iter, uint32_t playerId, uint32_t kind, uint32_t value))0x00509A40)
#define FUN_00509A90_IterNext    ((uint8_t (CC_THISCALL *)(void *iter, uint32_t *id))0x00509A90)
#define FUN_0051DA40_Search      ((void (CC_CDECL *)(int32_t *out, int32_t x, int32_t y, int32_t range, int32_t mask))0x0051DA40)
#define FUN_00508AB0_Pos         ((uint32_t (CC_CDECL *)(int32_t count))0x00508AB0)
#define FUN_005084C0_Value       ((uint32_t (CC_CDECL *)(uint32_t id))0x005084C0)
#define FUN_00510460_Notify      ((void (CC_THISCALL *)(void *owner, uint32_t id, uint32_t value))0x00510460)

namespace game::ai::agents {
/* an intruder entry (the owner's list at +0x978): the id word at +0, a count word at +2, the next entry at +0xC */
struct SAIIntruderEntry {
    uint16_t        id;              /* +0x00 */
    uint16_t        count;           /* +0x02 */
    uint8_t         reserved04[8];   /* +0x04 to +0x0B: not read here */
    SAIIntruderEntry *next;          /* +0x0C */
};

/* a slot of the slot list (the sub-object at +0x964): the id word at +0, a flag word at +2, the next slot at +0x10 */
struct SAIIntruderSlot {
    uint16_t        id;              /* +0x00 */
    uint16_t        flag;            /* +0x02 */
    uint8_t         reserved04[0x0C];/* +0x04 to +0x0F: not read here */
    SAIIntruderSlot *next;           /* +0x10 */
};

/* the slot list (the sub-object at the owner's +0x964): a count at +0xC and the head at +0x10 */
struct SAIIntruderSlotList {
    uint8_t         reserved00[0x0C];/* +0x00 to +0x0B: not read here */
    int32_t         count;           /* +0x0C: the number of slots (the scan adds more only below 10) */
    SAIIntruderSlot *head;           /* +0x10 */
};

/* a member of an attack group: the id word at +0, the next member at +0x10 */
struct SAIIntruderMember {
    uint16_t        id;              /* +0x00 */
    uint8_t         reserved02[0x0E];/* +0x02 to +0x0F: not read here */
    SAIIntruderMember *next;         /* +0x10 */
};

/* an attack group (the owner's list at +0xCC): the type at +8, the member count at +0xC, the members at +0x10, the next group at +0x24 */
struct SAIIntruderGroup {
    uint8_t         reserved00[8];   /* +0x00 to +0x07: not read here */
    uint32_t        type;            /* +0x08 */
    int32_t         count;           /* +0x0C */
    SAIIntruderMember *members;      /* +0x10 */
    uint8_t         reserved14[0x10];/* +0x14 to +0x23: not read here */
    SAIIntruderGroup *next;          /* +0x24 */
};

/* the iterator of the scan (the class of 0x509A40 and 0x509A90). Its size is not known: the frame of the original has room for
   0x14 bytes at that place, so the rebuilt scan keeps 0x14 bytes. */
struct SAIIntruderIterator {
    uint8_t         bytes[0x14];
};
}

static_assert(offsetof(game::ai::agents::SAIIntruderEntry, id) == 0x00, "SAIIntruderEntry layout");
static_assert(offsetof(game::ai::agents::SAIIntruderEntry, count) == 0x02, "SAIIntruderEntry layout");
static_assert(offsetof(game::ai::agents::SAIIntruderEntry, next) == 0x0C, "SAIIntruderEntry layout");
static_assert(offsetof(game::ai::agents::SAIIntruderSlot, id) == 0x00, "SAIIntruderSlot layout");
static_assert(offsetof(game::ai::agents::SAIIntruderSlot, flag) == 0x02, "SAIIntruderSlot layout");
static_assert(offsetof(game::ai::agents::SAIIntruderSlot, next) == 0x10, "SAIIntruderSlot layout");
static_assert(offsetof(game::ai::agents::SAIIntruderSlotList, count) == 0x0C, "SAIIntruderSlotList layout");
static_assert(offsetof(game::ai::agents::SAIIntruderSlotList, head) == 0x10, "SAIIntruderSlotList layout");
static_assert(offsetof(game::ai::agents::SAIIntruderMember, id) == 0x00, "SAIIntruderMember layout");
static_assert(offsetof(game::ai::agents::SAIIntruderMember, next) == 0x10, "SAIIntruderMember layout");
static_assert(offsetof(game::ai::agents::SAIIntruderGroup, type) == 0x08, "SAIIntruderGroup layout");
static_assert(offsetof(game::ai::agents::SAIIntruderGroup, count) == 0x0C, "SAIIntruderGroup layout");
static_assert(offsetof(game::ai::agents::SAIIntruderGroup, members) == 0x10, "SAIIntruderGroup layout");
static_assert(offsetof(game::ai::agents::SAIIntruderGroup, next) == 0x24, "SAIIntruderGroup layout");

using game::ai::agents::SAIIntruderEntry;
using game::ai::agents::SAIIntruderGroup;
using game::ai::agents::SAIIntruderIterator;
using game::ai::agents::SAIIntruderMember;
using game::ai::agents::SAIIntruderSlot;
using game::ai::agents::SAIIntruderSlotList;

/* a field of an object at a byte offset (the owner and the player's data are not rebuilt types) */
template <typename T>
static T &AIField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

namespace game::ai::agents {
/* 0x505A60 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable next; the owner and the field at +0x28 start at zero. */
CAIAgentIntruderCombat *CAIAgentIntruderCombat::Ctor()
{
    S4R_CAIAgent_Ctor(this, AI_INTRUDER_NAME);
    this->vtable = AI_VTABLE_CAIAGENTINTRUDERCOMBAT;
    this->owner = nullptr;
    this->kindIndex = 0;
    return this;
}
} /* namespace game::ai::agents */

CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_Ctor(CAIAgentIntruderCombat *self)
{
    return self->Ctor();
}

namespace game::ai::agents {
/* 0x505AA0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentIntruderCombat::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentIntruderCombat_DtorBody(CAIAgentIntruderCombat *self)
{
    self->DtorBody();
}

namespace game::ai::agents {
/* 0x505A80 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentIntruderCombat *CAIAgentIntruderCombat::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_DeletingDtor(CAIAgentIntruderCombat *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

namespace game::ai::agents {
/* 0x505BE0 (ret 4): sends the object 'id' to a free place near its own position (the default place of the owner, +0xF8
   and +0xFC, is used when the search finds nothing). The search 0x51DA40 looks for free places around the object's
   position with the player's bit as the mask; the place it finds is 0x508AB0 of the first result. The object is then
   placed by 0x5085F0 with the flag 0. Called by the tick for each slot without a flag. */
void CAIAgentIntruderCombat::SendToFreePlace(uint32_t id)
{
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    uint32_t playerId = AIField<uint32_t>(AIField<void *>(owner, AI_OWNER_PLAYER_DATA), AI_PLAYER_INDEX);
    uint32_t x = AIField<uint32_t>(owner, AI_OWNER_DEFAULT_X);
    int32_t y = AIField<int32_t>(owner, AI_OWNER_DEFAULT_Y);

    uint32_t pos = FUN_005082E0_EntryPos(id);
    int32_t searchOut[2] = {0, 0};
    int32_t mask = (1 << (playerId & 0x1F)) >> 1;
    FUN_0051DA40_Search(searchOut, static_cast<int32_t>(pos & 0xFFFF), static_cast<int32_t>(pos) >> 16, 0x20, mask);
    if (searchOut[0] > 0) {
        uint32_t found = FUN_00508AB0_Pos(searchOut[0]);
        x = found & 0xFFFF;
        y = static_cast<int32_t>(found) >> 16;
    }
    FUN_005085F0_Place(id, static_cast<int32_t>(x), y, 0);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentIntruderCombat_SendToFreePlace(CAIAgentIntruderCombat *self, uint32_t id)
{
    self->SendToFreePlace(id);
}

namespace game::ai::agents {
/* 0x505C70 (ret 0): the next kind of the scan. The index (+0x28) counts up to 5 and wraps to 0; the kind is read from the
   table at 0x65E760, and the scan (ScanKind) runs with it. Its result is the number of attacks of that scan. */
uint32_t CAIAgentIntruderCombat::NextScan()
{
    uint32_t index = this->kindIndex + 1;
    this->kindIndex = index;
    if (index > 5) {
        this->kindIndex = 0;
    }
    return ScanKind(AI_INTRUDER_KIND_TABLE[this->kindIndex]);
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_NextScan(CAIAgentIntruderCombat *self)
{
    return self->NextScan();
}

namespace game::ai::agents {
/* 0x505CA0 (ret 4): the scan of one kind. An iterator over the units of 'kind' of the player (0x509A40 and 0x509A90) gives
   each unit 'id' with its position (0x5082E0). When the position is valid for the player (0x51DD10 >= 0):
   - the nearest slot without a flag is found (its distance 0x5080A0; the list is the slot list of the owner, +0x964);
     if a slot has the unit's id as its flag, that slot's id is the target (the flag test breaks the loop);
   - if there is a target within 0x27 of the unit, the attack is counted and the target is updated (0x508400 gives the
     target object, whose word at +2 receives the unit's id; 0x5085F0 places the unit with flag 1);
   - otherwise, while the slot list has fewer than 10 entries, the attack groups of type 5 (with more than 5 members) are
     searched for the nearest member of type 2 (0x5084E0 gives its type and position; a member closer than 0x1E or the fifth
     member ends the group); the nearest is added to the slot list (0x514870 with mode 1) and updated as above.
   The result is the number of counted attacks. */
uint32_t CAIAgentIntruderCombat::ScanKind(uint32_t kind)
{
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    SAIIntruderSlotList *slots = reinterpret_cast<SAIIntruderSlotList *>(owner + AI_OWNER_SLOTS);
    uint32_t playerId = AIField<uint32_t>(AIField<void *>(owner, AI_OWNER_PLAYER_DATA), AI_PLAYER_INDEX);

    SAIIntruderIterator iter;
    uint32_t unitId = 0;
    uint32_t attacked = 0;
    FUN_00509A40_IterInit(&iter, playerId, kind, AIField<uint32_t>(owner, AI_OWNER_SCAN_VALUE));
    if (!FUN_00509A90_IterNext(&iter, &unitId))
        return 0;

    do {
        uint32_t pos = FUN_005082E0_EntryPos(unitId);
        int32_t x = static_cast<int32_t>(pos & 0xFFFF);
        int32_t y = static_cast<int32_t>(pos) >> 16;
        if (FUN_0051DD10_Check(playerId, x, y) >= 0) {
            /* the nearest slot without a flag (best, bestDist); a slot whose flag is the unit's id ends the loop */
            uint32_t best = 0;
            int32_t bestDist = 0x4000;
            bool hit = false;
            uint32_t hitId = 0;
            for (SAIIntruderSlot *slot = slots->head; slot; slot = slot->next) {
                if (slot->flag == 0) {
                    uint32_t slotPos = FUN_005082E0_EntryPos(slot->id);
                    int32_t dist = FUN_005080A0_Dist(x - static_cast<int32_t>(slotPos & 0xFFFF),
                                                     y - (static_cast<int32_t>(slotPos) >> 16));
                    if (dist < bestDist) {
                        bestDist = dist;
                        best = slot->id;
                    }
                } else if (slot->flag == unitId) {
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
                if (slots->count < 10) {
                    uint32_t groupBest = 0;
                    int32_t groupDist = 0x4000;
                    for (SAIIntruderGroup *group = reinterpret_cast<SAIIntruderGroup *>(AIField<void *>(owner, AI_OWNER_GROUPS));
                         group; group = group->next) {
                        if (group->type == 5 && group->count > 5) {
                            int32_t counted = 0;
                            for (SAIIntruderMember *member = group->members; member; member = member->next) {
                                uint32_t typeOfMember = 0;
                                int32_t mx = 0;
                                int32_t my = 0;
                                FUN_005084E0_Member(member->id, &typeOfMember, &mx, &my);
                                if (typeOfMember == 2) {
                                    int32_t dist = FUN_005080A0_Dist(mx - x, my - y);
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
                        FUN_00514870_SlotAdd(slots, groupBest, 1);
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
                void *target = FUN_00508400_Lookup(updateId, 0);
                if (target) {
                    AIField<uint16_t>(target, 2) = static_cast<uint16_t>(unitId);
                    FUN_005085F0_Place(updateId, x, y, 1);
                }
            }
        }
    } while (FUN_00509A90_IterNext(&iter, &unitId));
    return attacked;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_ScanKind(CAIAgentIntruderCombat *self, uint32_t kind)
{
    return self->ScanKind(kind);
}

namespace game::ai::agents {
/* 0x505AB0 (ret 8): slot 1, the tick. Pass 1: each intruder entry (the owner's list at +0x978) with a count that is still
   valid for the player (0x5082F0) and placed (0x51DD10 >= 0) is placed by 0x5085F0 with flag 1 and skipped. Every other
   entry clears its count (when it had one) and is added to the slot list (0x514870 with mode 2); the counter of these is
   taken. Then the counter is reduced by three scan results (NextScan, 0x505C70). Pass 2, when the counter is positive:
   every slot of the slot list with a zero flag is sent to a free place (SendToFreePlace), and the owner is told its id and
   value (0x5084C0, then 0x510460). The result is always 0. */
uint32_t CAIAgentIntruderCombat::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    uint32_t playerId = AIField<uint32_t>(AIField<void *>(owner, AI_OWNER_PLAYER_DATA), AI_PLAYER_INDEX);
    SAIIntruderSlotList *slots = reinterpret_cast<SAIIntruderSlotList *>(owner + AI_OWNER_SLOTS);

    uint32_t counter = 0;
    for (SAIIntruderEntry *entry = AIField<SAIIntruderEntry *>(owner, AI_OWNER_ENTRIES); entry;) {
        SAIIntruderEntry *next = entry->next;
        uint32_t count = entry->count;
        bool handled = false;
        if (count != 0 && FUN_005082F0_IsEntry(count)) {
            uint32_t pos = FUN_005082E0_EntryPos(count);
            int32_t x = static_cast<int32_t>(pos & 0xFFFF);
            int32_t y = static_cast<int32_t>(pos) >> 16;
            if (FUN_0051DD10_Check(playerId, x, y) >= 0) {
                FUN_005085F0_Place(entry->id, x, y, 1);
                handled = true;
            }
        }
        if (!handled) {
            if (count != 0)
                entry->count = 0;
            FUN_00514870_SlotAdd(slots, entry->id, 2);
            counter++;
        }
        entry = next;
    }

    counter -= NextScan();
    counter -= NextScan();
    counter -= NextScan();

    if (static_cast<int32_t>(counter) > 0) {
        for (SAIIntruderSlot *slot = slots->head; slot;) {
            SAIIntruderSlot *next = slot->next;
            if (slot->flag == 0) {
                SendToFreePlace(slot->id);
                uint32_t value = FUN_005084C0_Value(slot->id);
                FUN_00510460_Notify(owner, slot->id, value);
            }
            slot = next;
        }
    }
    return 0;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_Tick(CAIAgentIntruderCombat *self, uint32_t arg1, uint32_t arg2)
{
    return self->Tick(arg1, arg2);
}
