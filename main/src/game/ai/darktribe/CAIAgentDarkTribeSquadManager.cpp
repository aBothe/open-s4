/**
 * @file CAIAgentDarkTribeSquadManager.cpp
 * @brief CAIAgentDarkTribeSquadManager
 * @details
 *   `src/game/ai/CAIAgentDarkTribeSquadManager.cpp` (with `CAIAgentDarkTribeSquadManager.hpp`)
 *   the Dark Tribe's squad manager agent (vtable 0x5F71C0). Constructor inline in 0x511040 (store at 0x51113C). Rebuilt: the deleting destructor (0x5114C0), the body (0x5114E0), the tick (slot 1, 0x504B80: the phase at +0x28 selects MarkObjects; AttachMembers 7/4/9; the node list at +0xCC, the new or best node gets 0x510D90 with 2 and 3; then LinkNodes 6 and 7 and the draw of each unlinked node (0x514A30, 0x511B50 with 15 and 50, order 1)) and its helpers AttachMembers (0x5049A0, not the squad family's test), LinkNodes (0x504A80, the second search has no type test) and MarkObjects (0x504B00). Kept as calls: 0x510710, 0x510D90, 0x511B50, 0x514A30, 0x514CD0, 0x514870, 0x514970, 0x5082E0, 0x508400, and the object iterator 0x50BBC0, 0x50BBE0, 0x50BC00 (boundary: shared with other code; 0x455720 has 16 callers in the game). Load and Save are the base's. Checked: build, checkrets, the seed check (84 of 84), in game: Romans 1 (1269 of 1269), Dark Tribe mission 2 (`dark02.map`): the tick and AttachMembers, LinkNodes and MarkObjects run; the node draw and order were not reached in 25 s (not run).
 */

/*
 * CAIAgentDarkTribeSquadManager.cpp - CAIAgentDarkTribeSquadManager (CAIAgentDarkTribeSquadManager.hpp), the squad manager
 * agent of the Dark Tribe's AI (vtable 0x5F71C0). Rebuilt: the deleting destructor (0x5114C0), the body (0x5114E0), the tick
 * (slot 1, 0x504B80) and its helpers AttachMembers (0x5049A0), LinkNodes (0x504A80) and MarkObjects (0x504B00). The constructor
 * is inline in 0x511040 (original), so it is not rebuilt.
 *
 * The helpers are not the squad family's (CAIAgentSquads): AttachMembers takes the node whose flag 0x20000000 is clear (not the
 * link test), and LinkNodes' second search has no type test. MarkObjects walks the objects of a kind with the original's
 * iterator (0x50BBC0, 0x50BBE0, 0x50BC00: boundary, shared with other code) and marks the owner's slot with each object whose
 * lookup (0x508400) is empty or has a zero word at +8.
 *
 * The tick (0x504B80, ret 8): arg1 is the game time T. The phase (+0x28) selects one of four MarkObjects calls, then the
 * phase moves on. Then the owner's node list (+0xCC) is counted: when it holds fewer nodes than the owner's limit (+0x80 + +0x84
 * + 1), a new node from the bucket 2 gets the two assignments (0x510D90); otherwise the type-2 node with the smallest count gets
 * them. Unless the player's flag bit 30 is set, the two link passes run (LinkNodes slots 6 and 7), then each node of the list
 * with no link (+0x2C clear) draws once (the generator's bits 16..24 are masked with 0x1FF; the draw is taken before the time test),
 * and when lastTime + 0x1F4 + draw is not above T, the node's position (0x514A30) is assigned (0x511B50 with 15 and 50) and the
 * node is ordered (slot 8) with (1, packed position, 0).
 * The owner-side calls are kept (see AIConstants.hpp). Namespace game::ai.
 */
#include "s4.h"
#include "game/ai/AIObjectTable.hpp"
#include "game/map/MapPosition.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeSquadManager.hpp"
#include "game/ai/SAIOwnerNode.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeSquadManager;
using game::ai::SAIOwnerNode;

namespace game::ai::darktribe {

#define AI_DT_SQUAD_TYPE_TABLE  ((const uint32_t *)0x005F75C0)  /* the chain index of a type argument (the squad family's table) */
#define AI_DT_SQUAD_OWNER_CHAIN 0xC4                            /* owner+0xC4 + 4 * index: the node chain of the type */
#define AI_DT_SQUAD_OWNER_SLOT  0x20                            /* owner+0x20 + 4 * slot: the slot object (its entries at +0x10) */
#define AI_DT_SQUAD_OWNER_LIST  0xCC                            /* owner+0xCC: the node list (bucket 2) */
#define AI_DT_SQUAD_OWNER_BUCKETS 0x5C                          /* the base of the owner's bucket lists */
#define AI_DT_SQUAD_OWNER_POS   0xF8                            /* owner+0xF8 (x) and +0xFC (y): the owner's position for the new nodes */
#define AI_DT_SQUAD_OWNER_COUNT_A 0x28                          /* owner+0x28 and +0x2C: objects whose +0xC is added to the count */
#define AI_DT_SQUAD_OWNER_COUNT_B 0x2C
#define AI_DT_SQUAD_OWNER_LIMIT_A 0x80                          /* owner+0x80 and +0x84: the node limit (plus one) */
#define AI_DT_SQUAD_OWNER_LIMIT_B 0x84
#define AI_DT_SQUAD_LINK_FLAG   0x20000000                      /* node flag +0x38: the node is not used by AttachMembers */
#define AI_DT_SQUAD_RECORD_BIT  0x40000000                      /* the player's slot flag: the squad manager does nothing */
#define AI_DT_SQUAD_DRAW_MASK   0x1FF                           /* the draw of a node: bits 16 to 24 of the seed */
#define AI_DT_SQUAD_DRAW_BASE   0x1F4                           /* 500: added to the node's lastTime with the draw */
#define AI_DT_SQUAD_MINCOUNT    0x10000                         /* the start of the minimum search */

/* the object iterator of MarkObjects (0x50BBC0 fills it: kind at +0, the current object at +4, the player at +8; the
   iterator 0x50BBE0 / 0x50BC00 move the current object) */
struct SAIKindIterator {
    uint32_t kind;
    void *current;
    uint32_t player;
};
static_assert(sizeof(SAIKindIterator) == 12, "SAIKindIterator size");


/* the owner's field at a byte offset (the owner is not a rebuilt type) */
template <typename T>
static T &SquadManagerField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* 0x5114E0 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CAIAgentDarkTribeSquadManager::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}

/* 0x5114C0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeSquadManager *CAIAgentDarkTribeSquadManager::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x5049A0 (ret 0xC, thiscall; arguments: the slot, the type argument and the limit). The chain of the type (owner+0xC4 +
   4 * index, index = TYPE_TABLE[typeArg]) is matched against the entries of the slot (owner+0x20 + 4 * slot, entries at +0x10,
   the id is the word at +0). For an entry, the chain is searched from its current node for a node of the type whose +0x0C is
   below the limit and whose flag 0x20000000 is clear; that node gets the entry's id (0x514870 with 0), and the search goes on
   from the same node. When the chain runs out, each remaining entry goes to the bucket of the type (0x514CD0 at owner+0x5C)
   unless the current node is below the limit. */
void CAIAgentDarkTribeSquadManager::AttachMembers(uint32_t slot, uint32_t typeArg, uint32_t limit)
{
    void *owner = this->owner;
    uint32_t index = AI_DT_SQUAD_TYPE_TABLE[typeArg];
    FUN_00510710_Set(owner, index);
    void *slotObj = SquadManagerField<void *>(owner, AI_DT_SQUAD_OWNER_SLOT + 4 * slot);
    SAIOwnerNode *node = SquadManagerField<SAIOwnerNode *>(owner, AI_DT_SQUAD_OWNER_CHAIN + 4 * index);
    uint8_t *entry = SquadManagerField<uint8_t *>(slotObj, 0x10);

    while (node != nullptr && entry != nullptr) {
        bool matched = false;
        while (node != nullptr) {
            if (node->type == typeArg && node->active < static_cast<int32_t>(limit) && !(node->flags & AI_DT_SQUAD_LINK_FLAG)) {
                matched = true;
                break;
            }
            node = node->next;
        }
        if (!matched)
            break;
        uint8_t *nextEntry = SquadManagerField<uint8_t *>(entry, 0x10);
        S4R_CAITaskForce_AddCandidate(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(node), SquadManagerField<uint16_t>(entry, 0), 0);
        entry = nextEntry;
    }

    /* the rest: the node is the one the search stopped at (null when the chain ran out) */
    if (entry == nullptr)
        return;
    SAIOwnerNode *cur = node;
    do {
        uint8_t *nextEntry = SquadManagerField<uint8_t *>(entry, 0x10);
        if (cur == nullptr || cur->active >= static_cast<int32_t>(limit))
            cur = static_cast<SAIOwnerNode *>(FUN_00514CD0_Bucket(static_cast<uint8_t *>(owner) + AI_DT_SQUAD_OWNER_BUCKETS, typeArg));
        S4R_CAITaskForce_AddCandidate(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(cur), SquadManagerField<uint16_t>(entry, 0), 0);
        entry = nextEntry;
    } while (entry != nullptr);
}

/* 0x504A80 (ret 4, thiscall; the slot). The owner's chain of the slot (owner+0xC4 + 4 * slot) and the owner's node list (+0xCC)
   are paired: a chain node with no link (+0x2C clear) and flag 0x20000000 clear, and a list node with no link, are linked
   (0x514970: the list node is the one linked), and the list node gets order 6 with (-1, 0). The searches go on from the nodes
   reached, and the pass repeats until one of them runs out. */
void CAIAgentDarkTribeSquadManager::LinkNodes(uint32_t slot)
{
    void *owner = this->owner;
    SAIOwnerNode *chain = SquadManagerField<SAIOwnerNode *>(owner, AI_DT_SQUAD_OWNER_CHAIN + 4 * slot);
    SAIOwnerNode *list = SquadManagerField<SAIOwnerNode *>(owner, AI_DT_SQUAD_OWNER_LIST);
    for (;;) {
        while (chain != nullptr && (chain->squadLink != nullptr || (chain->flags & AI_DT_SQUAD_LINK_FLAG)))
            chain = chain->next;
        while (list != nullptr && list->squadLink != nullptr)
            list = list->next;
        if (list == nullptr || chain == nullptr)
            return;
        FUN_00514970_Link(list, chain);
        AI_NODE_ORDER(list, 6, 0xFFFFFFFFu, 0);
    }
}

/* 0x504B00 (ret 8, thiscall; the kind and the slot index): the objects of the kind for this player (the iterator 0x50BBC0 with
   the player p) each get a lookup (0x508400 with 0); an object whose lookup is empty or has a zero word at +8 is set into the
   owner's slot (owner+0x20 + 4 * slot, 0x514870 with 0). At most 10000 objects. */
void CAIAgentDarkTribeSquadManager::MarkObjects(uint32_t kind, uint32_t slot)
{
    void *owner = this->owner;
    void *slotObj = SquadManagerField<void *>(owner, AI_DT_SQUAD_OWNER_SLOT + 4 * slot);
    if (slotObj == nullptr)
        return;
    uint32_t p = AIOwnerPlayerIndex(owner);
    SAIKindIterator it;
    FUN_0050BBC0_IterInit(&it, p, kind);
    void *obj = FUN_0050BBE0_IterFirst(&it);
    uint32_t count = 0;
    while (obj != nullptr) {
        count += 1;
        if (count >= 10000)
            break;
        void *entry = S4R_AIObjectTable_AttachRecord(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj)), 0);
        if (entry == nullptr || SquadManagerField<uint32_t>(entry, 8) == 0)
            S4R_CAITaskForce_AddCandidate(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(slotObj), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj)), 0);
        obj = FUN_0050BC00_IterNext(&it);
    }
}

/* 0x504B80 (slot 1, ret 8, thiscall; arg1 is the game time T, arg2 is not read). Returns 0. The phase, the node list and the
   draws are described in the file header. The node list's counts are the original's; the list's sum and its type-2 sum are not
   used by the tick (they are not kept). */
uint32_t CAIAgentDarkTribeSquadManager::Tick(uint32_t time, uint32_t arg2)
{
    (void)arg2;
    void *owner = this->owner;
    uint32_t phase = this->phase;
    switch (phase) {
    case 1:
        MarkObjects(0x1D, 2);
        break;
    case 3:
        MarkObjects(0x20, 3);
        break;
    case 5:
        MarkObjects(0x34, 7);
        break;
    case 6:
        MarkObjects(0x36, 4);
        break;
    default:
        break;
    }
    this->phase = (phase + 1) & 7;
    AttachMembers(7, 0xB, 3);
    AttachMembers(4, 0xC, 3);
    AttachMembers(9, 0xD, 1);
    FUN_00510710_Set(owner, 2);

    SAIOwnerNode *best = nullptr;
    int32_t c = SquadManagerField<int32_t>(SquadManagerField<void *>(owner, AI_DT_SQUAD_OWNER_COUNT_B), 0x0C) +
                SquadManagerField<int32_t>(SquadManagerField<void *>(owner, AI_DT_SQUAD_OWNER_COUNT_A), 0x0C);
    if (c > 0) {
        /* the node list: n counts the nodes, and the minimum over the type-2 nodes gives the best one */
        SAIOwnerNode *node = SquadManagerField<SAIOwnerNode *>(owner, AI_DT_SQUAD_OWNER_LIST);
        uint32_t n = 0;
        int32_t minCount = AI_DT_SQUAD_MINCOUNT;
        for (; node != nullptr; node = node->next) {
            n += 1;
            if (node->type == 2) {
                if (node->active < minCount) {
                    minCount = node->active;
                    best = node;
                }
            }
        }
        int32_t limit = SquadManagerField<int32_t>(owner, AI_DT_SQUAD_OWNER_LIMIT_A) +
                        SquadManagerField<int32_t>(owner, AI_DT_SQUAD_OWNER_LIMIT_B) + 1;
        if (static_cast<int32_t>(n) < limit) {
            /* a new node of the bucket 2 gets the two assignments */
            void *fresh = FUN_00514CD0_Bucket(static_cast<uint8_t *>(owner) + AI_DT_SQUAD_OWNER_BUCKETS, 2);
            uint32_t packed = (SquadManagerField<uint32_t>(owner, AI_DT_SQUAD_OWNER_POS + 4) << 16) +
                              SquadManagerField<uint32_t>(owner, AI_DT_SQUAD_OWNER_POS);
            FUN_00510D90_Assign(owner, fresh, packed, 2, 10);
            packed = (SquadManagerField<uint32_t>(owner, AI_DT_SQUAD_OWNER_POS + 4) << 16) +
                     SquadManagerField<uint32_t>(owner, AI_DT_SQUAD_OWNER_POS);
            FUN_00510D90_Assign(owner, fresh, packed, 3, 5);
        } else if (best != nullptr) {
            uint32_t id = SquadManagerField<uint16_t>(SquadManagerField<void *>(best, 0x10), 0);
            const uint32_t pos = static_cast<uint32_t>(static_cast<int>(game::ai::ObjectPackedPosition(id)));
            FUN_00510D90_Assign(owner, best, pos, 2, 10);
            FUN_00510D90_Assign(owner, best, pos, 3, 5);
        }
    }

    uint32_t p = AIOwnerPlayerIndex(owner);
    if (AIPlayerSlotFlags(p) & AI_DT_SQUAD_RECORD_BIT)
        return 0;
    LinkNodes(6);
    LinkNodes(7);

    SAIOwnerNode *node = SquadManagerField<SAIOwnerNode *>(owner, AI_DT_SQUAD_OWNER_LIST);
    while (node != nullptr) {
        SAIOwnerNode *next = node->next;
        if (node->squadLink == nullptr) {
            uint32_t d = AIDrawBits(AI_DT_SQUAD_DRAW_MASK);
            if (static_cast<uint32_t>(node->lastTime + AI_DT_SQUAD_DRAW_BASE + d) <= time) {
                game::map::CellCoord at = {0, 0};
                if (S4R_CAITaskForce_FirstMemberPosition(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(node), &at.x, reinterpret_cast<int32_t *>(&at.y))) {
                    if (FUN_00511B50_Assign(owner, &at.x, &at.y, 15, 50)) {
                        uint32_t packed = static_cast<uint32_t>(static_cast<int>(at.Packed()));
                        AI_NODE_ORDER(node, 1, packed, 0);
                    }
                }
            }
        }
        node = next;
    }
    return 0;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_DtorBody(CAIAgentDarkTribeSquadManager *self)
{
    self->DtorBody();
}

CAIAgentDarkTribeSquadManager *CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_DeletingDtor(CAIAgentDarkTribeSquadManager *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_AttachMembers(CAIAgentDarkTribeSquadManager *self, uint32_t slot, uint32_t typeArg, uint32_t limit)
{
    self->AttachMembers(slot, typeArg, limit);
}

void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_LinkNodes(CAIAgentDarkTribeSquadManager *self, uint32_t slot)
{
    self->LinkNodes(slot);
}

void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_MarkObjects(CAIAgentDarkTribeSquadManager *self, uint32_t kind, uint32_t slot)
{
    self->MarkObjects(kind, slot);
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_Tick(CAIAgentDarkTribeSquadManager *self, uint32_t time, uint32_t arg2)
{
    return self->Tick(time, arg2);
}
