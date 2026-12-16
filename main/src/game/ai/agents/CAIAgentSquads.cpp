/**
 * @file CAIAgentSquads.cpp
 * @brief CAIAgentSquads
 * @details
 *   `src/game/ai/CAIAgentSquads.cpp` (with `CAIAgentSquads.hpp`)
 *   the squad management agent (vtable 0x5F5F48), built by 0x512650 with the name "squad management" (owner +0x24). Rebuilt: the constructor (0x506DD0), the deleting destructor (0x506DF0), the body (0x506E10), the tick (slot 1, 0x506F80, the frame and the mapping are in the file header) and its two helpers AttachMembers (0x506E20) and LinkNodes (0x506F00) (both names are guesses from their use). Load and Save are the base's. Owner side kept as calls (original addresses): 0x508560 (object of an id, its +0x10 read), 0x5082E0 (packed position), 0x5080A0 (distance), 0x508230 (value of an id), 0x510710, 0x510C90 (remove a node from the owner's list), 0x510E90 (give a node its target), 0x513290 (owner counts), 0x514CD0 (owner bucket), 0x514870 (set a member), 0x514970 (link), 0x5B043E (_ftol). The attack agent SetCounters 0x503730 (at owner+0xAF4) is called as the rebuilt function. The tick's nested helpers are rebuilt in the rows below (SAISquadList, SAISquadTable). Checks (2026-12-10): checkrets 0 mismatches of 1236 hooks; Romans 1 for 60 s: the tick runs 24 times (temporary hit log, removed; 12 start/out pairs in the seed run), the seed trace identical with the 9 squad hooks left out (84 of 84 lines); Vikings 1 for 60 s: identical (84 of 84), 12 runs. Reached: the first pass, the second node pass, AttachMembers and LinkNodes (both 12 times in each run), the pick of pass D, the order block and the order 2. Not reached in these runs: the early exit (0x5072a1), the reset and the record block (gate: the sums never passed Y above 15 and X above 10), the pass A picks (bothCount above 0). Random-map.ps1 ran through with the final build; no exception line.
 */

/*
 * CAIAgentSquads.cpp - CAIAgentSquads (CAIAgentSquads.hpp), the squad management agent (vtable 0x5F5F48). Rebuilt: the
 * constructor (0x506DD0), the deleting destructor (0x506DF0), the body (0x506E10, a jump to the base body), the tick
 * (slot 1, 0x506F80), AttachMembers (0x506E20) and LinkNodes (0x506F00). Load and Save are the base's (CAIAgent.cpp).
 *
 * Frame and mapping of the tick (0x506F80, ret 8, thiscall; the two stack arguments are not read). The original's frame is
 * 0x410 bytes; the rebuild names the locals instead. The owner (self+0x24) is the player's AI object; player = owner+0x04
 * and p = player+0x0C. Its five SAISquadList objects are at owner+0x108 (list A), +0x294 (B), +0x420 (C), +0x5AC (D) and
 * +0x738 (E). The stack SAISquadTable (count at +0x00, 48 entries of 20 bytes) gets the id (word), the flags (bit 0 from
 * SetFlag, bit 1 when an order is given), a, b, c and d (the node or object the tick stores for the entry). The node chain
 * is owner+0xCC (SAIOwnerNode: type +0x08, active +0x0C, flags +0x38, id +0x3C, next +0x24). The sums are named after their
 * use: sumK2..sumK5 (the keys 2 to 5 of the registered nodes, slot 4), nCand (registered nodes), nUnder (the nodes below
 * lim, and then the draw 1..4), deficit (the sum of lim - active), nZeroK5 (key 5 not above 0). lim = [0x7D2918] *
 * owner+0xA0 + [0x7D2908]. c28, c2C, c30, c34 are the +0xC counts of the objects at owner+0x28, +0x2C, +0x30 and +0x34;
 * X = sumK3 + c2C, Y = sumK2 + c28, S = c28 + c2C, T = sumK5 + c34 + sumK4 + c30 + X + Y.
 * The original functions that stay original (the owner side and the object table; the names are the addresses):
 *   0x508560 (CAIEntityInfoTower::AttachToId, rebuilt: attaches the id's tower info and returns it; its +0x10 dword is read),
 *   0x5082E0 (packed position of an id: x low word, y high word),
 *   0x5080A0 (distance of two offsets: x, y), 0x508230 (the value of an id), 0x510710, 0x510C90 (remove a node from the
 *   owner's list), 0x510E90 (give a node its target), 0x513290 (the owner's counts), 0x514CD0 (a bucket of the owner's
 *   lists at owner+0x5C), 0x514870 (set a member), 0x514970 (link a node to another), 0x5B043E (_ftol: the truncation).
 *   The attack agent's SetCounters (0x503730, at owner+0xAF4) is the rebuilt CAIAgentAttack function.
 * The nested helpers are rebuilt: SAISquadList.cpp (0x50B560, 0x50B6A0), SAISquadTable.cpp (0x50B960, 0x50B990, 0x50BA20,
 * 0x50BA50), and this file (0x506E20 AttachMembers, 0x506F00 LinkNodes).
 *
 * Random numbers: the AI generator at 0x7D894C (seed +0, counter +4), drawn in the original's order: the kind-4 draws
 * (pick D), the draws of the unflagged entries within distance 100 (pick E), and the 1..4 draw of nUnder.
 */
#include "s4.h"
#include "game/ai/AIObjectTable.hpp"
#include "game/map/MapPosition.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentAttack.hpp"
#include "game/ai/agents/CAIAgentSquads.hpp"
#include "game/ai/SAIOwnerNode.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"
#include "game/ai/agents/SAISquadList.hpp"
#include "game/ai/agents/SAISquadTable.hpp"
#include "game/ai/agents/SAISquadTableEntry.hpp"
#include "game/ai/agents/SAISquadListEntry.hpp"
#include "game/CObjectList.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentAttack;
using game::ai::agents::CAIAgentSquads;
using game::ai::agents::SAISquadList;
using game::ai::agents::SAISquadListEntry;
using game::ai::agents::SAISquadTable;
using game::ai::agents::SAISquadTableEntry;

#define AI_VTABLE_CAIAGENTSQUADS ((const void *)0x005F5F48)
#define AI_SQUADS_NAME           ((const char *)0x0065EA50)   /* 'squad management' */

/* the owner's fields (the player's AI object), by offset */
#define AI_SQUADS_OWNER_PLAYER   0x04
#define AI_SQUADS_OWNER_LIMIT    0xA0      /* the limit base a0 */
#define AI_SQUADS_OWNER_SLOTS    0x20      /* the slot objects: owner + 0x20 + 4 * slot (their chain at +0x10) */
#define AI_SQUADS_OWNER_CHAINS   0xC4      /* the node chains of the types: owner + 0xC4 + 4 * index */
#define AI_SQUADS_OWNER_NODES    0xCC      /* the node chain (bucket 2 of the owner's lists) */
#define AI_SQUADS_OWNER_BUCKETS  0x5C      /* the base of the owner's bucket lists (0x514CD0) */
#define AI_SQUADS_OWNER_ATTACK   0xAF4     /* the embedded CAIAgentAttack (SetCounters) */
#define AI_SQUADS_OWNER_B6C      0xB6C     /* an int of the owner: the pass B order needs 2 or more */
#define AI_SQUADS_OWNER_CAC      0xCAC     /* the count of unmatched nodes (nUnder) stored by the tick */
#define AI_SQUADS_LIST_A         0x108
#define AI_SQUADS_LIST_B         0x294
#define AI_SQUADS_LIST_C         0x420
#define AI_SQUADS_LIST_D         0x5AC
#define AI_SQUADS_LIST_E         0x738

/* the game's globals of the squad tick and its tables */
#define AI_SQUADS_LIMIT_MUL      GAME_VAR(int32_t, 0x007D2918)
#define AI_SQUADS_LIMIT_ADD      GAME_VAR(int32_t, 0x007D2908)
#define AI_SQUADS_PICK_CAP       GAME_VAR(int32_t, 0x007D2928)
#define AI_SQUADS_TYPE_TABLE     ((const uint32_t *)0x005F75C0)  /* the chain index of a type argument (AttachMembers) */
#define AI_SQUADS_RECORD_TABLE   0x00805F48                      /* a record pointer per player, stride 0x17C (word 0: count, +8: pointer) */
#define AI_SQUADS_RECORD_STRIDE  0x17C
#define AI_SQUADS_TEAM_MEMBERS   0x008078B0                      /* the members of a team: zero-terminated, stride 0x20 */
#define AI_SQUADS_MEMBER_TABLE   0x007D8978                      /* the member records (stride 0x58, +0x10 and +0x34 are summed) */
#define AI_SQUADS_MEMBER_STRIDE  0x58
#define AI_SQUADS_PLAYER_RECORD  0x007D89B0                      /* the player's 0x58-byte record (+4 and +8 are the draw's factors) */
#define AI_SQUADS_PLAYER_STRIDE  0x58

/* the owner-side calls (the original's functions, kept as calls; the arguments are the original's) */
#define FUN_00510C90_RemoveNode  ((void (CC_THISCALL *)(void *owner, void *node))0x00510C90)
#define FUN_00510E90_Assign      ((void (CC_THISCALL *)(void *owner, void *node, uint32_t value, uint32_t count))0x00510E90)
#define FUN_00513290_Counts      ((void (CC_THISCALL *)(void *owner, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4))0x00513290)

/* a field of an object at a byte offset (the owner and the other AI objects are not rebuilt types here) */
template <typename T>
static T &SquadsField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the player's record word at +off (the 0x58-byte records at 0x7D89B0 indexed by the player) */
static int32_t PlayerRecordWord(uint32_t player, uint32_t off)
{
    return *reinterpret_cast<int32_t *>(AI_SQUADS_PLAYER_RECORD + AI_SQUADS_PLAYER_STRIDE * player + off);
}

namespace game::ai::agents {
/* 0x506DD0 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable next; the owner starts at zero. */
CAIAgentSquads *CAIAgentSquads::Ctor()
{
    S4R_CAIAgent_Ctor(this, AI_SQUADS_NAME);
    this->vtable = AI_VTABLE_CAIAGENTSQUADS;
    this->owner = nullptr;
    return this;
}
} /* namespace game::ai::agents */

CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_Ctor(CAIAgentSquads *self)
{
    return self->Ctor();
}

namespace game::ai::agents {
/* 0x506E10 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentSquads::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentSquads_DtorBody(CAIAgentSquads *self)
{
    self->DtorBody();
}

namespace game::ai::agents {
/* 0x506DF0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentSquads *CAIAgentSquads::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_DeletingDtor(CAIAgentSquads *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

namespace game::ai::agents {
/* 0x506E20 (ret 12, thiscall; arguments: the slot a1, the type argument a2, the limit a3). AttachMembers. The chain of the
   type (owner+0xC4 + 4 * index, index = 0x5F75C0[a2]) is matched against the entries of the slot (owner+0x20 + 4 * a1,
   its entry chain at +0x10, each entry linked by its id as the word at +0). For an entry, the chain is scanned from its
   current node for a node of type a2 whose +0x0C is below a3 and whose +0x2C link is clear or of type 5; the node gets the
   entry's id (0x514870 with 0). The scan keeps the node for the next entry. When the chain runs out, each remaining entry
   goes to the bucket of type a2 (0x514CD0 at owner+0x5C) unless the current bucket node is below a3. */
void CAIAgentSquads::AttachMembers(uint32_t slot, uint32_t typeArg, uint32_t limit)
{
    void *owner = this->owner;
    uint32_t index = AI_SQUADS_TYPE_TABLE[typeArg];
    FUN_00510710_Set(owner, index);
    owner = this->owner;
    void *slotObj = SquadsField<void *>(owner, AI_SQUADS_OWNER_SLOTS + 4 * slot);
    void *node = SquadsField<void *>(owner, AI_SQUADS_OWNER_CHAINS + 4 * index);
    void *entry = SquadsField<void *>(slotObj, 0x10);

    while (node != nullptr && entry != nullptr) {
        bool matched = false;
        while (node != nullptr) {
            if (SquadsField<uint32_t>(node, 0x08) == typeArg &&
                SquadsField<int32_t>(node, 0x0C) < static_cast<int32_t>(limit)) {
                void *link = SquadsField<void *>(node, 0x2C);
                if (link == nullptr || SquadsField<uint32_t>(link, 0x08) == 5) {
                    matched = true;
                    break;
                }
            }
            node = SquadsField<void *>(node, 0x24);
        }
        if (!matched)
            break;
        void *nextEntry = SquadsField<void *>(entry, 0x10);
        S4R_CAITaskForce_AddCandidate(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(node), SquadsField<uint16_t>(entry, 0), 0);
        entry = nextEntry;
    }

    /* the rest of the entries: node is null here (the chain ran out) */
    if (entry == nullptr)
        return;
    void *cur = node;
    do {
        void *nextEntry = SquadsField<void *>(entry, 0x10);
        if (cur == nullptr || SquadsField<int32_t>(cur, 0x0C) >= static_cast<int32_t>(limit))
            cur = FUN_00514CD0_Bucket(static_cast<uint8_t *>(owner) + AI_SQUADS_OWNER_BUCKETS, typeArg);
        S4R_CAITaskForce_AddCandidate(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(cur), SquadsField<uint16_t>(entry, 0), 0);
        entry = nextEntry;
    } while (entry != nullptr);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentSquads_AttachMembers(CAIAgentSquads *self, uint32_t slot, uint32_t typeArg, uint32_t limit)
{
    self->AttachMembers(slot, typeArg, limit);
}

namespace game::ai::agents {
/* 0x506F00 (ret 4, thiscall, one argument: the slot a1). LinkNodes. The first node of the chain (owner+0xC4 + 4 * a1)
   whose +0x2C link is clear and the first type 5 node of the owner's list (+0xCC) with a clear link are linked (0x514970);
   the chain's node gets order 6 with the value -1 (slot 8: 6, -1, 0). The two searches continue from the nodes reached. */
void CAIAgentSquads::LinkNodes(uint32_t slot)
{
    void *owner = this->owner;
    void *node = SquadsField<void *>(owner, AI_SQUADS_OWNER_CHAINS + 4 * slot);
    void *head = SquadsField<void *>(owner, AI_SQUADS_OWNER_NODES);
    for (;;) {
        while (node != nullptr && SquadsField<void *>(node, 0x2C) != nullptr)
            node = SquadsField<void *>(node, 0x24);
        if (head != nullptr) {
            while (head != nullptr &&
                   !(SquadsField<uint32_t>(head, 0x08) == 5 && SquadsField<void *>(head, 0x2C) == nullptr))
                head = SquadsField<void *>(head, 0x24);
        }
        if (node == nullptr || head == nullptr)
            return;
        FUN_00514970_Link(node, head);
        AI_NODE_ORDER(node, 6, 0xFFFFFFFFu, 0);
    }
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentSquads_LinkNodes(CAIAgentSquads *self, uint32_t slot)
{
    self->LinkNodes(slot);
}

namespace game::ai::agents {
/* 0x506F80 (slot 1, ret 8, thiscall): the squad tick (see the frame at the top of this file). Returns 0x5000 on the early
   exit (the node with the largest active value is removed and its slot 2 called), else 0xA000 when the sum of the owner's
   two counts (+0x28 and +0x2C) is above 10, else 0. */
uint32_t CAIAgentSquads::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    void *owner = this->owner;
    void *playerObj = SquadsField<void *>(owner, AI_SQUADS_OWNER_PLAYER);
    uint32_t p = SquadsField<uint32_t>(playerObj, 0x0C);

    SAISquadList *listA = reinterpret_cast<SAISquadList *>(static_cast<uint8_t *>(owner) + AI_SQUADS_LIST_A);
    SAISquadList *listB = reinterpret_cast<SAISquadList *>(static_cast<uint8_t *>(owner) + AI_SQUADS_LIST_B);
    S4R_SAISquadList_Refresh(listA);
    S4R_SAISquadList_Refresh(listB);

    SAISquadTable table{};   /* the stack table, count 0 */

    /* pass A: each entry p (from 1) of list A goes into the table when the object's +0x10 count (0x508560) is above 0 or
       the entry's third value is above 0; a = 0x80000000, b = the third value, c = the count */
    uint32_t nA = listA->count;
    for (uint32_t i = 1; i <= nA; ++i) {
        uint32_t id = listA->entry[i].id;
        int32_t third = static_cast<int32_t>(listA->entry[i].third);
        void *obj = game::ai::entities::CAIEntityInfoTower::AttachToId(id);
        int32_t cnt = SquadsField<int32_t>(obj, 0x10);
        if (cnt > 0 || third > 0)
            S4R_SAISquadTable_Add(&table, id, 0x80000000u, static_cast<uint32_t>(third), static_cast<uint32_t>(cnt));
    }

    /* pass B: each entry of list B is added with its third value as a, a = 0x80000000 as b and 0 as c */
    uint32_t nB = listB->count;
    for (uint32_t i = 0; i < nB; ++i) {
        const SAISquadListEntry &e = listB->entry[i + 1];
        S4R_SAISquadTable_Add(&table, e.id, e.third, 0x80000000u, 0);
    }

    /* pass C: the node chain. lim is the limit of the active values; the sums and the extremes are kept as the original
       keeps them (min and max of the active values, the node with the max, the count below lim and its deficit). */
    int32_t a0 = SquadsField<int32_t>(owner, AI_SQUADS_OWNER_LIMIT);
    int32_t lim = static_cast<int32_t>(static_cast<uint32_t>(AI_SQUADS_LIMIT_MUL) * static_cast<uint32_t>(a0) +
                                       static_cast<uint32_t>(AI_SQUADS_LIMIT_ADD));
    int32_t nCand = 0;
    int32_t maxAct = 0;
    void *maxNode = nullptr;
    int32_t nUnder = 0;
    int32_t deficit = 0;
    int32_t sumK2 = 0, sumK3 = 0, sumK4 = 0, sumK5 = 0;
    int32_t nZeroK5 = 0;

    void *node = SquadsField<void *>(owner, AI_SQUADS_OWNER_NODES);
    while (node != nullptr) {
        void *next = SquadsField<void *>(node, 0x24);
        if (SquadsField<uint32_t>(node, 0x08) == 5) {
            int32_t act = SquadsField<int32_t>(node, 0x0C);
            if (act <= 0) {
                AI_NODE_SLOT2(node, 1);
            } else {
                int32_t idx = -1;
                uint32_t flags = SquadsField<uint32_t>(node, 0x38);
                uint32_t id = SquadsField<uint32_t>(node, 0x3C);
                if ((flags & 0x1000) && static_cast<int32_t>(id) > 0)
                    idx = S4R_SAISquadTable_SetFlag(&table, id, 1);
                if (idx < 0) {
                    /* not in the table: order (0, 0, 0), removed from the owner's list, slot 2 */
                    AI_NODE_ORDER(node, 0, 0, 0);
                    FUN_00510C90_RemoveNode(owner, node);
                    --nCand;
                    AI_NODE_SLOT2(node, 1);
                } else {
                    table.entry[idx].d = node;
                    ++nCand;
                    sumK2 += static_cast<int32_t>(AI_NODE_KEY(node, 2));
                    sumK3 += static_cast<int32_t>(AI_NODE_KEY(node, 3));
                    sumK4 += static_cast<int32_t>(AI_NODE_KEY(node, 4));
                    int32_t k5 = static_cast<int32_t>(AI_NODE_KEY(node, 5));
                    sumK5 += k5;
                    if (k5 <= 0)
                        ++nZeroK5;
                    if (maxAct < act) {
                        maxAct = act;
                        maxNode = node;
                    }
                    if (act < lim) {
                        ++nUnder;
                        deficit += lim - act;
                    }
                }
            }
        }
        node = next;
    }

    /* the table's counts: the entries (all), those with c above 0 (pos), those with bit 0 clear (unflag), and both */
    int32_t cnt = static_cast<int32_t>(table.count);
    int32_t bothCount = 0;
    int32_t unflagCount = 0;
    for (int32_t i = 0; i < cnt; ++i) {
        const SAISquadTableEntry &e = table.entry[i];
        int32_t unflag = (e.flags & 1) ? 0 : 1;
        int32_t pos = (static_cast<int32_t>(e.c) > 0) ? 1 : 0;
        unflagCount += unflag;
        if (pos && unflag)
            ++bothCount;
    }

    /* the owner's four counts and the sums with them */
    void *obj28 = SquadsField<void *>(owner, 0x28);
    void *obj2C = SquadsField<void *>(owner, 0x2C);
    void *obj30 = SquadsField<void *>(owner, 0x30);
    void *obj34 = SquadsField<void *>(owner, 0x34);
    int32_t c28 = SquadsField<int32_t>(obj28, 0x0C);
    int32_t c2C = SquadsField<int32_t>(obj2C, 0x0C);
    int32_t c30 = SquadsField<int32_t>(obj30, 0x0C);
    int32_t c34 = SquadsField<int32_t>(obj34, 0x0C);
    int32_t Y = sumK2 + c28;
    int32_t X = sumK3 + c2C;
    int32_t S = c28 + c2C;
    sumK4 += c30;
    sumK5 += c34;

    /* the early exit: a node above twice lim (the largest active value) is removed and its slot 2 called */
    if (S < lim && maxAct > 2 * lim && unflagCount > 0 && maxNode != nullptr) {
        FUN_00510C90_RemoveNode(owner, maxNode);
        AI_NODE_SLOT2(maxNode, 1);
        return 0x5000;
    }

    /* the order block: when S (or the cap) is reached with deficit and an unflagged entry, the first unflagged entry gets
       order 2 from the bucket object, its flag bit 1, the deficit grows by lim, nUnder grows, and its d is the bucket */
    int32_t cap = (a0 == 0 && S > 0 && lim > S) ? S : lim;
    if (S - deficit >= cap && unflagCount > 0) {
        void *bucket = FUN_00514CD0_Bucket(static_cast<uint8_t *>(owner) + AI_SQUADS_OWNER_BUCKETS, 5);
        int32_t idx = S4R_SAISquadTable_FirstUnflagged(&table, 0);
        uint32_t id = table.entry[idx].id;
        AI_NODE_ORDER(bucket, 2, id, 0);
        table.entry[idx].flags |= 2;
        deficit += lim;
        ++nUnder;
        table.entry[idx].d = bucket;
    }

    /* the second node pass: a divisor from the owner's counts (nCand or nUnder), the nodes of type 5 below a limit get
       their target (0x510E90) and order 2 (the id of the table object of the node, 0 when none) */
    uint32_t b6c = SquadsField<uint32_t>(owner, AI_SQUADS_OWNER_B6C);
    bool sPos = S > 0;
    bool cond = sPos && static_cast<int32_t>(b6c) >= 2 && deficit == 0;
    int32_t divisor = cond ? nCand : nUnder;
    int32_t numer = cond ? S : deficit;
    int32_t limit2 = cond ? 0x1869F : lim;
    if (sPos && divisor > 0) {
        int32_t m = (numer < S) ? S : numer;
        int32_t q = m / divisor;
        if (q > 0) {
            if (q > AI_SQUADS_PICK_CAP)
                q = AI_SQUADS_PICK_CAP;
            void *n2 = SquadsField<void *>(owner, AI_SQUADS_OWNER_NODES);
            while (n2 != nullptr) {
                void *nxt = SquadsField<void *>(n2, 0x24);
                if (SquadsField<uint32_t>(n2, 0x08) == 5 && SquadsField<int32_t>(n2, 0x0C) < limit2) {
                    uint32_t flags = SquadsField<uint32_t>(n2, 0x38);
                    uint32_t id2 = (flags & 0x1000) ? SquadsField<uint32_t>(n2, 0x3C) : 0;
                    game::simulation::ObjectBase *obj2 = game::simulation::CObjectList::Instance()[id2];
                    uint32_t v = static_cast<uint32_t>(static_cast<int>(obj2->pos));
                    FUN_00510E90_Assign(owner, n2, v, static_cast<uint32_t>(q));
                    AI_NODE_ORDER(n2, 2, id2, 0);
                }
                n2 = nxt;
            }
        }
    }

    /* the picks: pick1 (the first index) and pick2 (the second one), -1 when none */
    int32_t pick1 = -1;
    int32_t pick2 = -1;
    if (bothCount > 0) {
        /* A: the flagged entry with the smallest c, and the unflagged entry with the largest b */
        int32_t minC = 0x7FFFFFFF;
        int32_t maxB = static_cast<int32_t>(0x80000000u);
        for (int32_t i = 0; i < cnt; ++i) {
            const SAISquadTableEntry &e = table.entry[i];
            if (e.flags & 3) {
                if (!(minC < static_cast<int32_t>(e.c))) {
                    minC = static_cast<int32_t>(e.c);
                    pick1 = i;
                }
            } else {
                if (!(maxB >= static_cast<int32_t>(e.b))) {
                    maxB = static_cast<int32_t>(e.b);
                    pick2 = i;
                }
            }
        }
    } else {
        /* D: the flagged entries whose node is of kind 4 and whose squad time has passed: the smallest draw is pick1 */
        int32_t minV = 0x7FFFFFFF;
        for (int32_t i = 0; i < cnt; ++i) {
            const SAISquadTableEntry &e = table.entry[i];
            if ((e.flags & 3) == 0 || e.d == nullptr)
                continue;
            void *nd = e.d;
            if (SquadsField<uint8_t>(nd, 0x37) != 4)
                continue;
            uint32_t t = SquadsField<uint32_t>(nd, 0x48) - AI_GAME_TICK;
            if (t <= 0x4B)
                continue;
            const uint32_t draw = AIRandom().Next();
            int32_t v = static_cast<int32_t>((draw + e.a + e.b) & 0xFF);
            if (!(minV < v)) {
                minV = v;
                pick1 = i;
            }
        }
        if (pick1 >= 0) {
            /* E: the unflagged entries within distance 100 of pick1's position: the largest draw is pick2 */
            const game::map::MapPosition posC = game::ai::ObjectPackedPosition(table.entry[pick1].id);
            int32_t maxVal = static_cast<int32_t>(0x80000000u);
            for (int32_t i = 0; i < cnt; ++i) {
                const SAISquadTableEntry &e = table.entry[i];
                if (e.flags & 3)
                    continue;
                const game::map::MapPosition pi = game::ai::ObjectPackedPosition(e.id);
                int32_t dHi = pi.Y() - posC.Y();
                int32_t dLo = pi.X() - posC.X();
                if (S4R_AIMapCell_Distance_5080A0(dLo, dHi) >= 100)
                    continue;
                const uint32_t draw = AIRandom().Next();
                int32_t v = static_cast<int32_t>((draw + e.a + e.b) & 0xFF);
                if (maxVal < v) {
                    maxVal = v;
                    pick2 = i;
                }
            }
        }
    }

    /* the order: both picks valid and different; pick1's node is not of kind 2, nor of kind 4 before its time (when
       there are no flagged entries with c above 0); pick2's c is at least twice pick1's */
    if (pick1 >= 0 && pick2 >= 0 && pick1 != pick2) {
        void *pickNode = table.entry[pick1].d;
        if (pickNode != nullptr) {
            bool allowed = true;
            if (bothCount <= 0) {
                uint32_t kind = SquadsField<uint8_t>(pickNode, 0x37);
                if (kind == 2) {
                    allowed = false;
                } else if (kind == 4) {
                    uint32_t t2 = SquadsField<uint32_t>(pickNode, 0x48) + 0x4B;
                    if (!(t2 < AI_GAME_TICK))
                        allowed = false;
                }
            }
            if (allowed && static_cast<int32_t>(table.entry[pick2].c) >= 2 * static_cast<int32_t>(table.entry[pick1].c)) {
                uint32_t idB = table.entry[pick2].id;
                AI_NODE_ORDER(pickNode, 2, idB, 0);
            }
        }
    }

    /* OUT: the two helpers of the tick (AttachMembers slot 6, type 8, limit 2; LinkNodes slot 3) */
    AttachMembers(6, 8, 2);
    LinkNodes(3);

    /* the total T of the sums, and the attack agent's counters (step T, strength v) from the player's record */
    int32_t T = sumK5 + sumK4 + X + Y;
    int32_t v = 0;
    if (T > 0) {
        v = static_cast<int32_t>(static_cast<double>(PlayerRecordWord(p, 0x08)) *
                                 static_cast<double>(PlayerRecordWord(p, 0x04)) / static_cast<double>(T));
    }
    S4R_CAIAgentAttack_SetCounters(reinterpret_cast<CAIAgentAttack *>(static_cast<uint8_t *>(owner) + AI_SQUADS_OWNER_ATTACK),
                                   static_cast<uint32_t>(T), static_cast<uint32_t>(v));
    S4R_SAISquadList_Refresh(reinterpret_cast<SAISquadList *>(static_cast<uint8_t *>(owner) + AI_SQUADS_LIST_D));
    S4R_SAISquadList_Refresh(reinterpret_cast<SAISquadList *>(static_cast<uint8_t *>(owner) + AI_SQUADS_LIST_C));
    S4R_SAISquadList_Refresh(reinterpret_cast<SAISquadList *>(static_cast<uint8_t *>(owner) + AI_SQUADS_LIST_E));

    /* the tuning of the deficit (it takes the value of the table below) and the value e1 for the owner's counts */
    int32_t D = Y - 2 * X;
    int32_t e1 = 0;
    if (D >= 0) {
        if (D > 12) {
            deficit = 0;
            e1 = 16;
        } else if (D > 6) {
            deficit = 4;
            e1 = 12;
        } else {
            deficit = 12;
            e1 = 12;
        }
    } else {
        int32_t nd = -D;
        if (nd > 12) {
            deficit = 16;
            e1 = 0;
        } else if (nd <= 6) {
            deficit = 12;
            e1 = 12;
        } else {
            deficit = 12;
            e1 = 4;
        }
    }

    /* the player's record: when its count is not 1, nUnder is drawn (1 to 4) if the sum of the keys is below the eighth
       of X + Y and Y is above 10 */
    uint32_t recAddr = AI_SQUADS_RECORD_TABLE + AI_SQUADS_RECORD_STRIDE * p;
    int32_t recCount = *reinterpret_cast<int32_t *>(recAddr);
    if (recCount != 1 && Y > 10) {
        int32_t t8 = (X + Y) / 8;
        if (sumK4 < t8) {
            const uint32_t draw = AIRandom().Next();
            nUnder = static_cast<int32_t>(draw & 3) + 1;
        }
    }

    /* V: the halved difference of nZeroK5 and c34, capped at 2 */
    int32_t V1raw = (nZeroK5 - c34) / 2;
    int32_t V = (V1raw > 0) ? ((V1raw >= 2) ? 2 : V1raw) : 0;

    /* the gate of the record block */
    int32_t XY = X + Y;
    int32_t absD = (D < 0) ? -D : D;
    bool gate = true;
    if (Y <= 15)
        gate = false;
    else if (X <= 10)
        gate = false;
    else if (absD > 30 && XY <= 120)
        gate = false;
    else if (absD > 45 && XY <= 240)
        gate = false;
    else if (absD > 60)
        gate = false;

    if (gate) {
        void *q = *reinterpret_cast<void **>(recAddr + 8);
        int32_t q14 = SquadsField<int32_t>(q, 0x14);
        if (q14 > 0 && T > q14) {
            int32_t q18 = SquadsField<int32_t>(q, 0x18);
            bool reset = false;
            if (q18 <= 0) {
                reset = true;
            } else {
                /* the team's members (zero-terminated), the sum of the member records' two fields, times q18 / 100 */
                uint32_t team = AI_PLAYER_TEAM_TABLE[p];
                const uint32_t *members = reinterpret_cast<const uint32_t *>(AI_SQUADS_TEAM_MEMBERS + 0x20 * team);
                uint32_t acc = 0;
                for (uint32_t k = 0; members[k] != 0; ++k) {
                    uint32_t mrec = AI_SQUADS_MEMBER_TABLE + AI_SQUADS_MEMBER_STRIDE * members[k];
                    acc += SquadsField<uint32_t>(reinterpret_cast<void *>(mrec), 0x34) +
                           SquadsField<uint32_t>(reinterpret_cast<void *>(mrec), 0x10);
                }
                int32_t prod = static_cast<int32_t>(static_cast<uint32_t>(q18) * acc);
                int32_t res = prod / 100;
                if (T > res)
                    reset = true;
            }
            if (reset) {
                deficit = 0;
                nUnder = 0;
                e1 = 0;
            }
        }
    }

    /* the owner's count nUnder (when the player's flag is clear), and the deficit takes nUnder */
    if (SquadsField<int32_t>(playerObj, 0x10) == 0) {
        SquadsField<int32_t>(owner, AI_SQUADS_OWNER_CAC) = nUnder;
        if (nUnder > 0) {
            deficit += nUnder;
            nUnder = 0;
        }
    }

    uint32_t packed1 = (static_cast<uint32_t>(V) << 16) | static_cast<uint32_t>(nUnder);
    uint32_t packed2 = (static_cast<uint32_t>(e1) << 16) | static_cast<uint32_t>(deficit);
    FUN_00513290_Counts(owner, 0x1E, packed2, packed1, 0);

    int32_t Sf = SquadsField<int32_t>(SquadsField<void *>(owner, 0x28), 0x0C) +
                 SquadsField<int32_t>(SquadsField<void *>(owner, 0x2C), 0x0C);
    return (Sf <= 10) ? 0u : 0xA000u;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentSquads_Tick(CAIAgentSquads *self, uint32_t arg1, uint32_t arg2)
{
    return self->Tick(arg1, arg2);
}
