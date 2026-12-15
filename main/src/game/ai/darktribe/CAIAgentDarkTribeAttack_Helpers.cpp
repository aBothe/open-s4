/*
 * CAIAgentDarkTribeAttack_Helpers.cpp - the helpers of the Dark Tribe's attack agent's tick (CAIAgentDarkTribeAttack.cpp, the
 * tick is in CAIAgentDarkTribeAttack_Tick.cpp). Rebuilt: 0x501D50 (HasCountedNode), 0x501D80 (HasKindNode), 0x501DC0
 * (Locate), 0x501DE0 (NodesReady), 0x501E40 (BucketsReady), 0x501EF0 (OrderMode), 0x501F60 (OrderLinked), 0x501FE0
 * (OrderNine), 0x502070 (OrderFlagged), 0x5025A0 (CountMode8), 0x502620 (CountFlagged), 0x502680 (FlaggedAreTen),
 * 0x5026D0 (SetFlagByMode), 0x502740 (ClearFlags) and 0x5027A0 (SetCandidate). Not rebuilt (by size, original calls):
 * 0x5020F0, 0x5023F0 and 0x502840 (the world map's search and the attack's position checks; their tables are the map's).
 *
 * The lists: the owner's node lists are the shamans' list (+0xE0), the attack's kind list (+0xE4) and the buckets of the
 * owner's lists (the iterator of SAIOwnerIterator, bucket b at owner+0x5C). The owner-side calls 0x508C90, 0x514760 and
 * the attack finder (the object at 0x65FE28, its slot 0) are kept as calls. The random generator is not used here.
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/SAIOwnerNode.hpp"

using game::ai::darktribe::CAIAgentDarkTribeAttack;
using game::ai::SAIOwnerIterator;
using game::ai::SAIOwnerNode;

namespace game::ai::darktribe {

#define AI_DT_ATTACK_FLAG_SET   0x20000000    /* the node flag of the attack (set by 0x5026D0, read by most helpers) */
#define AI_DT_ATTACK_FLAGS_MASK 0xFF0         /* the mode bits of a node's flags (mode = (flags & 0xFF0) >> 4) */
#define AI_DT_ATTACK_BUCKET     7             /* the bucket of the attack's nodes (owner's lists, the iterator's index) */
#define AI_DT_ATTACK_BUCKET_B   2             /* the bucket 2 (the second half of BucketsReady) */
#define AI_DT_ATTACK_BUCKET_8   8             /* the bucket 8 (CountMode8, NodesReady) */
#define AI_DT_ATTACK_KIND_RANGE 0xF           /* the range of 0x508C90 */
#define AI_DT_ATTACK_KIND_LAST  0xA           /* the node kind (kind37) that 0x501D80 and 0x502680 accept */
#define AI_DT_ATTACK_ORDER_LINK 3             /* order mode 3: the linked nodes (0x501F60) */
#define AI_DT_ATTACK_ORDER_NINE 9             /* order mode 9: the mode 6 nodes (0x501FE0) */
#define AI_DT_ATTACK_ORDER_E    0xE           /* order mode 0xE: the flagged nodes (0x502070) */
#define AI_DT_ATTACK_ORDER_SIX  6             /* order mode 6: the link of a flagged node (0x502070) */
#define AI_DT_ATTACK_ORDER_SEVEN 7            /* order mode 7: the nodes of the mode given to 0x501EF0 */
#define AI_DT_ATTACK_ORDER_C    0xC           /* order mode 0xC (flag set) or 0xB (flag clear) in 0x5025A0 */
#define AI_DT_ATTACK_ORDER_B    0xB

/* the owner's node list at a byte offset (the owner is not a rebuilt type) */
static SAIOwnerNode *AttackListHead(void *owner, uint32_t offset)
{
    return *reinterpret_cast<SAIOwnerNode **>(static_cast<uint8_t *>(owner) + offset);
}

/* the packed position of the attack's order: y in the high word, x in the low word (the owner's position of the state) */
static uint32_t AttackPacked(CAIAgentDarkTribeAttack *self)
{
    return static_cast<uint32_t>(static_cast<int>(self->pos.Packed()));
}

/* 0x501D50 (ret 0, thiscall): the shamans' list (owner+0xE0) has a node with a count above zero and a link (+0x2C). */
uint8_t CAIAgentDarkTribeAttack::HasCountedNode()
{
    SAIOwnerNode *node = AttackListHead(this->owner, AI_OWNER_LIST_SHAMANS);
    while (node != nullptr) {
        if (node->active > 0 && node->squadLink != nullptr)
            return 1;
        node = node->next;
    }
    return 0;
}

/* 0x501D80 (ret 4, thiscall; the wanted flag): the attack's kind list (owner+0xE4) has a node with a count above zero and,
   when the flag is zero, that is enough; otherwise the node's kind (+0x37) must be 0xA. */
uint8_t CAIAgentDarkTribeAttack::HasKindNode(uint32_t wanted)
{
    SAIOwnerNode *node = AttackListHead(this->owner, AI_OWNER_LIST_ATTACK_KIND);
    while (node != nullptr) {
        if (node->active > 0) {
            if (wanted == 0)
                return 1;
            if (node->kind37 == AI_DT_ATTACK_KIND_LAST)
                return 1;
        }
        node = node->next;
    }
    return 0;
}

/* 0x501DC0 (ret 0, thiscall): the owner-side locate of the attack's position (0x508C90 with the position fields, the owner's
   value at +0x104 and the range 15). Returns al, which the callers test. */
uint8_t CAIAgentDarkTribeAttack::Locate()
{
    uint32_t value = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(this->owner) + 0x104);
    return FUN_00508C90_Locate(&this->pos.x, &this->pos.y, value, AI_DT_ATTACK_KIND_RANGE);
}

/* 0x501DE0 (ret 0, thiscall): the nodes of bucket 8 whose mode is 1 (flags & 0xFF0 == 0x10) must have kind 1 (+0x37); returns
   1 when none of them breaks the rule. */
uint8_t CAIAgentDarkTribeAttack::NodesReady()
{
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET_8);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if ((node->flags & AI_DT_ATTACK_FLAGS_MASK) == 0x10) {
            if (node->kind37 != 1)
                return 0;
        }
    }
    return 1;
}

/* 0x501E40 (ret 0, thiscall): the bucket 7 nodes with the attack flag must have kind 8 (and their link, when it has one, kind 8);
   then the bucket 2 nodes with the flag must have kind 8. Returns 1 when all of them hold. */
uint8_t CAIAgentDarkTribeAttack::BucketsReady()
{
    void *owner = this->owner;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (node->flags & AI_DT_ATTACK_FLAG_SET) {
            if (node->kind37 != 8)
                return 0;
            SAIOwnerNode *link = static_cast<SAIOwnerNode *>(node->squadLink);
            if (link != nullptr && link->kind37 != 8)
                return 0;
        }
    }
    it.Begin(static_cast<uint8_t *>(owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET_B);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (node->flags & AI_DT_ATTACK_FLAG_SET) {
            if (node->kind37 != 8)
                return 0;
        }
    }
    return 1;
}

/* 0x501EF0 (ret 4, thiscall; the mode): the bucket 7 nodes of this mode get order 7 with the attack's position (see
   AttackPacked; the position words of the owner at +0xF8 and +0xFC, not the attack's own). */
void CAIAgentDarkTribeAttack::OrderMode(uint32_t mode)
{
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    uint32_t packed = (*reinterpret_cast<uint32_t *>(owner + 0xFC) << 16) + *reinterpret_cast<uint32_t *>(owner + 0xF8);
    SAIOwnerIterator it;
    it.Begin(owner + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (((node->flags >> 4) & 0xFF) == mode)
            AI_NODE_ORDER(node, AI_DT_ATTACK_ORDER_SEVEN, packed, 0);
    }
}

/* 0x501F60 (ret 0, thiscall): when the locate (0x501DC0) succeeds, each bucket 7 node with a link gets order 3 with the attack's
   position; the count of those orders stops at the rank (+0x30). Returns the count (0 when the locate fails). */
uint32_t CAIAgentDarkTribeAttack::OrderLinked()
{
    if (!Locate())
        return 0;
    uint32_t packed = AttackPacked(this);
    uint32_t count = 0;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (node->squadLink != nullptr) {
            AI_NODE_ORDER(node, AI_DT_ATTACK_ORDER_LINK, packed, 0);
            count += 1;
            if (static_cast<int32_t>(count) >= static_cast<int32_t>(this->valueB))
                break;
        }
    }
    return count;
}

/* 0x501FE0 (ret 0, thiscall): when the locate succeeds, each bucket 7 node of mode 6 (flags & 0xFF0 == 0x30) gets order 9 with the
   attack's position, and the count of them is returned. Otherwise the order mode 3 of OrderMode runs and 0 is returned. */
uint32_t CAIAgentDarkTribeAttack::OrderNine()
{
    if (!Locate()) {
        OrderMode(AI_DT_ATTACK_ORDER_LINK);
        return 0;
    }
    uint32_t packed = AttackPacked(this);
    uint32_t count = 0;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if ((node->flags & AI_DT_ATTACK_FLAGS_MASK) == 0x30) {
            AI_NODE_ORDER(node, AI_DT_ATTACK_ORDER_NINE, packed, 0);
            count += 1;
        }
    }
    return count;
}

/* 0x502070 (ret 0, thiscall): each bucket 7 node with the attack flag gets order 0xE with the attack's position; its link (if any)
   gets order 6 (0, 0). Returns the count of the flagged nodes. */
uint32_t CAIAgentDarkTribeAttack::OrderFlagged()
{
    uint32_t packed = AttackPacked(this);
    uint32_t count = 0;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (node->flags & AI_DT_ATTACK_FLAG_SET) {
            AI_NODE_ORDER(node, AI_DT_ATTACK_ORDER_E, packed, 0);
            count += 1;
            SAIOwnerNode *link = static_cast<SAIOwnerNode *>(node->squadLink);
            if (link != nullptr)
                AI_NODE_ORDER(link, AI_DT_ATTACK_ORDER_SIX, 0, 0);
        }
    }
    return count;
}

/* 0x5025A0 (ret 4, thiscall; the flag): each bucket 8 node of mode 1 (flags & 0xFF0 == 0x10) is counted and gets order 0xC (the
   flag is not zero) or 0xB (the flag is zero), with (0, 0). Returns the count. */
uint32_t CAIAgentDarkTribeAttack::CountMode8(uint32_t flag)
{
    uint32_t count = 0;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET_8);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if ((node->flags & AI_DT_ATTACK_FLAGS_MASK) == 0x10) {
            count += 1;
            AI_NODE_ORDER(node, flag != 0 ? AI_DT_ATTACK_ORDER_C : AI_DT_ATTACK_ORDER_B, 0, 0);
        }
    }
    return count;
}

/* 0x502620 (ret 0, thiscall): the bucket 7 nodes with the attack flag are counted; a flagged node of kind 2 (+0x37) makes the
   result -1. Returns the count, or -1. */
int32_t CAIAgentDarkTribeAttack::CountFlagged()
{
    int32_t count = 0;
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (node->flags & AI_DT_ATTACK_FLAG_SET) {
            count += 1;
            if (node->kind37 == 2)
                return -1;
        }
    }
    return count;
}

/* 0x502680 (ret 0, thiscall): every bucket 7 node with the attack flag has kind 0xA (+0x37); 1 when so (also when there is none). */
uint8_t CAIAgentDarkTribeAttack::FlaggedAreTen()
{
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (node->flags & AI_DT_ATTACK_FLAG_SET) {
            if (node->kind37 != AI_DT_ATTACK_KIND_LAST)
                return 0;
        }
    }
    return 1;
}

/* 0x5026D0 (ret 4, thiscall; the mode): each bucket 7 node of this mode gets the attack flag (0x20000000). */
void CAIAgentDarkTribeAttack::SetFlagByMode(uint32_t mode)
{
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        if (((node->flags >> 4) & 0xFF) == mode)
            node->flags |= AI_DT_ATTACK_FLAG_SET;
    }
}

/* 0x502740 (ret 0, thiscall): the attack flag is cleared on each bucket 7 node and on its link. */
void CAIAgentDarkTribeAttack::ClearFlags()
{
    SAIOwnerIterator it;
    it.Begin(static_cast<uint8_t *>(this->owner) + AI_OWNER_LIST_BASE, AI_DT_ATTACK_BUCKET);
    while (it.Next()) {
        SAIOwnerNode *node = it.cur;
        node->flags &= ~AI_DT_ATTACK_FLAG_SET;
        SAIOwnerNode *link = static_cast<SAIOwnerNode *>(node->squadLink);
        if (link != nullptr)
            link->flags &= ~AI_DT_ATTACK_FLAG_SET;
    }
}

/* 0x5027A0 (ret 0xC, thiscall; the kind, the rank and the urgent flag). A negative rank clears the candidate (kind 0, rank -1).
   Otherwise a zero rank is 2 and a zero kind is 1; while the state is IDLE and the rank is below the stored one, the candidate
   is stored. An urgent candidate (the agent's key and parent are set) gets its scheduler key cleared (SetKey with 0). The state
   becomes CHECK (1) when no kind-0 node is counted; otherwise the original's 0x5023F0 (1, 0) runs, and when it is zero the
   candidate is cleared, else the flag of mode 0xA is set. */
void CAIAgentDarkTribeAttack::SetCandidate(uint32_t kind, uint32_t rank, uint32_t urgent)
{
    if (static_cast<int32_t>(rank) < 0) {
        this->valueA = 0;
        this->valueB = 0xFFFFFFFFu;
        return;
    }
    if (rank == 0)
        rank = 2;
    if (kind == 0)
        kind = 1;
    if (this->state != 0)
        return;
    if (static_cast<int32_t>(this->valueB) >= static_cast<int32_t>(rank))
        return;
    this->valueB = rank;
    this->valueA = kind;
    if (urgent != 0 && this->key1 != 0 && this->parent != nullptr)
        S4R_CAIScheduler_SetKey(this->parent, this, 0);
    if (!HasKindNode(0)) {
        this->state = 1;
        return;
    }
    if (FUN_005023F0_Original(this, 1, 0) == 0) {
        this->valueA = 0;
        this->valueB = 0xFFFFFFFFu;
        return;
    }
    SetFlagByMode(0xA);
    this->state = 1;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_HasCountedNode(CAIAgentDarkTribeAttack *self)
{
    return self->HasCountedNode();
}

uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_HasKindNode(CAIAgentDarkTribeAttack *self, uint32_t wanted)
{
    return self->HasKindNode(wanted);
}

uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Locate(CAIAgentDarkTribeAttack *self)
{
    return self->Locate();
}

uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_NodesReady(CAIAgentDarkTribeAttack *self)
{
    return self->NodesReady();
}

uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_BucketsReady(CAIAgentDarkTribeAttack *self)
{
    return self->BucketsReady();
}

void CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderMode(CAIAgentDarkTribeAttack *self, uint32_t mode)
{
    self->OrderMode(mode);
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderLinked(CAIAgentDarkTribeAttack *self)
{
    return self->OrderLinked();
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderNine(CAIAgentDarkTribeAttack *self)
{
    return self->OrderNine();
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderFlagged(CAIAgentDarkTribeAttack *self)
{
    return self->OrderFlagged();
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_CountMode8(CAIAgentDarkTribeAttack *self, uint32_t flag)
{
    return self->CountMode8(flag);
}

int32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_CountFlagged(CAIAgentDarkTribeAttack *self)
{
    return self->CountFlagged();
}

uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_FlaggedAreTen(CAIAgentDarkTribeAttack *self)
{
    return self->FlaggedAreTen();
}

void CC_THISCALL S4R_CAIAgentDarkTribeAttack_SetFlagByMode(CAIAgentDarkTribeAttack *self, uint32_t mode)
{
    self->SetFlagByMode(mode);
}

void CC_THISCALL S4R_CAIAgentDarkTribeAttack_ClearFlags(CAIAgentDarkTribeAttack *self)
{
    self->ClearFlags();
}

void CC_THISCALL S4R_CAIAgentDarkTribeAttack_SetCandidate(CAIAgentDarkTribeAttack *self, uint32_t kind, uint32_t rank, uint32_t urgent)
{
    self->SetCandidate(kind, rank, urgent);
}
