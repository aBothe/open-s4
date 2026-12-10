/*
 * CAIAgentAttack_Nodes.cpp - the node list helpers of CAIAgentAttack (CAIAgentAttack.hpp): AssignAttackers (0x503B00),
 * CountMode3Nodes (0x503CF0), RemoveNodesOfMode (0x503D50), NotifyMode3Nodes (0x503DB0), FindNodeNear (0x503E60,
 * stdcall) and ProcessNodes (0x503EE0).
 *
 * The owner's lists: the owner (agent+0x24) has its node lists at owner+0x5C (the base of the iterators: bucket 2, the
 * list head at owner+0xCC, chained by +0x24; SAIOwnerIterator.hpp). The nodes are SAIOwnerNode (SAIOwnerNode.hpp).
 * The original functions that stay original: 0x514FC0 and 0x514FE0 (the iterator, in SAIOwnerIterator.hpp), 0x513E90
 * (remove a node from the owner's list: the owner is this, the node the argument), 0x514760 (set the node's kind, with
 * the owner's counts), 0x514A30 (the packed position of a node by its id word), 0x51DA40 (the search of objects near a
 * position with a mask).
 *
 * Frame of 0x503B00 (AssignAttackers, a 0x1A8-byte frame; the layout the rebuild keeps as local arrays): the limit (+0),
 * the popped count (+4), the count of the agent (+8: countHi * 0x10000 + countLo), the heap size (+0xC), the heap slots
 * from +0x10 (8 bytes each: the node, then its key; slot 0 is a sentinel with the key 0x7FFFFFFF), the argument (+0x1AC).
 * The heap is a max heap by the key (slot 4 of the node, called with 2); the processing takes the top, then the last
 * slot replaces the top and sifts down. The original has no bound on the inserts (see BUGS.md).
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/CAIAgentAttack.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/SAIOwnerNode.hpp"

using game::ai::CAIAgentAttack;
using game::ai::SAIOwnerIterator;
using game::ai::SAIOwnerNode;

/* the original's functions called here (see the header comment) */
#define FUN_00513E90_RemoveNode  ((void (CC_THISCALL *)(void *owner, void *node))0x00513E90)
#define FUN_00514760_SetKind     ((void (CC_THISCALL *)(void *node, uint32_t kind))0x00514760)
#define FUN_00514A30_Position    ((uint8_t (CC_THISCALL *)(void *node, int32_t *x, int32_t *y))0x00514A30)
#define FUN_0051DA40_Search      ((uint8_t (CC_CDECL *)(int32_t *out, int32_t x, int32_t y, int32_t range, uint32_t mask))0x0051DA40)

/* the node kinds and flags of the lists (the original's values) */
#define AI_NODE_TYPE_CANDIDATE   5        /* +0x08 of the candidates of AssignAttackers */
#define AI_NODE_MODE_MASK        0xFF0    /* the mode bits of the flags (the mode is the value >> 4) */
#define AI_NODE_MODE_MODE3       0x30     /* the mode 3 nodes */
#define AI_NODE_MODE_MODE4       0x40     /* the mode 4 nodes (the processed ones) */
#define AI_NODE_FLAG_NOTIFIED    0x4000000 /* the flag that a node was notified (not sent again in the call) */
#define AI_NODE_NOTIFY_WAIT      0x3E8    /* 1000 ticks after the last change */
#define AI_NODE_DRAW_BASE        0xB9     /* the draw's base (plus the random value below 0x80 and the last time) */
#define AI_NODE_KIND_DRAWN       2        /* +0x37: the nodes that are drawn against the time */
#define AI_NODE_ORDER_NOTIFY     4        /* the mode of the notify order (slot 8) */
#define AI_NODE_ORDER_ASSIGN     3        /* the mode of the assign order (slot 8) */
#define AI_NODE_KIND_SET         6        /* the kind set on each assigned node (0x514760) */
#define AI_NODE_KEY_ARG          2        /* the argument of the key (slot 4) */
#define AI_FIND_RANGE            0x20     /* the search range of FindNodeNear */
#define AI_HEAP_TOP_KEY          0x7FFFFFFF /* the sentinel key of heap slot 0 */

/* a field of an object at a byte offset (the owner is not a rebuilt type) */
template <typename T>
static T &NodesField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the owner's list iterator (the base is owner + 0x5C, the bucket is 2) */
static void BeginOwnerList(SAIOwnerIterator *it, void *owner)
{
    it->Begin(static_cast<uint8_t *>(owner) + AI_OWNER_LIST_BASE, AI_OWNER_LIST_INDEX);
}

/* the node is taken out of the owner's list (0x513E90, this = the owner) */
static void RemoveOwnerNode(void *owner, SAIOwnerNode *node)
{
    FUN_00513E90_RemoveNode(owner, node);
}

/* 0x503B00 (ret 4, thiscall, one argument: arg): AssignAttackers. The count of the agent (countHi * 0x10000 + countLo, the
   target position) must be above 0. The limit is the owner's base (+0xA0) minus its fifth, minus 1; an argument other
   than 0 replaces it (a positive argument is the limit when smaller; a negative one is added to the base first). The
   limit is at most 50 and must be above 0. Every node of the owner's list 2 (+0xCC) with type 5 and a key (slot 4 with 2)
   that is not 0 goes into a max heap by the key. Then the top is processed while the popped count is below the limit:
   FUN_00514760(node, 6) sets its kind and the order (slot 8, 3, count, 0) is given. The result is 1 when a node was
   processed. */
uint8_t CC_THISCALL S4R_CAIAgentAttack_AssignAttackers(CAIAgentAttack *self, uint32_t arg)
{
    int32_t total = static_cast<int32_t>(self->countHi) * 0x10000 + static_cast<int32_t>(self->countLo);
    if (total < 1)
        return 0;

    uint8_t *owner = static_cast<uint8_t *>(self->owner);
    int32_t base = NodesField<int32_t>(owner, AI_OWNER_LIMIT_BASE);
    int32_t limit = (base - base / 5) - 1;
    int32_t p = static_cast<int32_t>(arg);
    if (p != 0) {
        if (p < 0)
            p += base;
        if (p < limit)
            limit = p;
    }
    if (limit <= 0)
        return 0;
    if (limit > AI_ASSIGN_MAX)
        limit = AI_ASSIGN_MAX;

    /* the heap: slot 0 is the sentinel; the slots 1 to 50 are the nodes (the frame of the original holds 50) */
    SAIOwnerNode *heapNode[AI_ASSIGN_HEAP_SLOTS];
    uint32_t heapKey[AI_ASSIGN_HEAP_SLOTS];
    heapNode[0] = nullptr;
    heapKey[0] = AI_HEAP_TOP_KEY;
    int32_t size = 0;

    for (SAIOwnerNode *node = NodesField<SAIOwnerNode *>(owner, AI_OWNER_LIST_BASE + 0x68 + AI_OWNER_LIST_INDEX * 4);
         node != nullptr;) {
        SAIOwnerNode *following = node->next;
        if (node->type == AI_NODE_TYPE_CANDIDATE) {
            uint32_t key = AI_NODE_KEY(node, AI_NODE_KEY_ARG);
            if (key != 0 && size + 1 < AI_ASSIGN_HEAP_SLOTS) {
                /* sift up: the parents with a smaller key move down */
                ++size;
                int32_t i = size;
                while (i > 1 && heapKey[i >> 1] < key) {
                    heapNode[i] = heapNode[i >> 1];
                    heapKey[i] = heapKey[i >> 1];
                    i >>= 1;
                }
                heapNode[i] = node;
                heapKey[i] = key;
            }
        }
        node = following;
    }

    int32_t popped = 0;
    while (size > 0) {
        if (popped >= limit)
            break;
        SAIOwnerNode *top = heapNode[1];
        if (top != nullptr) {
            FUN_00514760_SetKind(top, AI_NODE_KIND_SET);
            AI_NODE_ORDER(top, AI_NODE_ORDER_ASSIGN, static_cast<uint32_t>(total), 0);
            ++popped;
        }
        /* pop: the last slot replaces the top and sifts down from slot 1 */
        SAIOwnerNode *last = heapNode[size];
        uint32_t lastKey = heapKey[size];
        --size;
        int32_t hole = 1;
        while (hole <= (size >> 1)) {
            int32_t child = hole * 2;
            if (child < size && heapKey[child] < heapKey[child + 1])
                child++;
            if (lastKey >= heapKey[child])
                break;
            heapNode[hole] = heapNode[child];
            heapKey[hole] = heapKey[child];
            hole = child;
        }
        heapNode[hole] = last;
        heapKey[hole] = lastKey;
    }
    return popped > 0 ? 1 : 0;
}

/* 0x503CF0 (ret 0, thiscall): CountMode3Nodes. Counts the nodes of the owner's list with the mode 3 (flags & 0xFF0 == 0x30).
   A counted node whose +0x37 is 2 gives -1 at once; otherwise the count is the result. */
int32_t CC_THISCALL S4R_CAIAgentAttack_CountMode3Nodes(CAIAgentAttack *self)
{
    int32_t count = 0;
    SAIOwnerIterator it;
    BeginOwnerList(&it, self->owner);
    while (it.Next()) {
        while ((it.cur->flags & AI_NODE_MODE_MASK) != AI_NODE_MODE_MODE3) {
            if (!it.Next())
                return count;
        }
        ++count;
        if (it.cur->kind37 == AI_NODE_KIND_DRAWN)
            return -1;
    }
    return count;
}

/* 0x503D50 (ret 4, thiscall, one argument: the mode): RemoveNodesOfMode. Every node of the owner's list whose mode
   ((flags >> 4) & 0xFF) is the argument is removed from the list (0x513E90, this = the owner). */
void CC_THISCALL S4R_CAIAgentAttack_RemoveNodesOfMode(CAIAgentAttack *self, uint32_t mode)
{
    void *owner = self->owner;
    SAIOwnerIterator it;
    BeginOwnerList(&it, owner);
    while (it.Next()) {
        while (((it.cur->flags >> 4) & 0xFF) != mode) {
            if (!it.Next())
                return;
        }
        RemoveOwnerNode(owner, it.cur);
    }
}

/* 0x503DB0 (ret 0, thiscall): NotifyMode3Nodes. Every node with the mode 3 is counted and its order (slot 8, 4, the
   agent's target player, 0) is given. Returns the count. */
int32_t CC_THISCALL S4R_CAIAgentAttack_NotifyMode3Nodes(CAIAgentAttack *self)
{
    int32_t count = 0;
    SAIOwnerIterator it;
    BeginOwnerList(&it, self->owner);
    while (it.Next()) {
        while ((it.cur->flags & AI_NODE_MODE_MASK) != AI_NODE_MODE_MODE3) {
            if (!it.Next())
                return count;
        }
        ++count;
        AI_NODE_ORDER(it.cur, AI_NODE_ORDER_NOTIFY, self->targetPlayer, 0);
    }
    return count;
}

/* 0x503E60 (stdcall, three arguments: the node, the range and the out pointer; ret 0xC): FindNodeNear. The out value is
   0 first. The node's packed position (0x514A30) must be valid; then the search 0x51DA40 looks for an object near it with
   the mask of the node's flags nibble (0x807724 + (flags & 0xF) * 4). When it finds one, the out value is its id. Returns
   whether the out value is above 0. The original never reads the range argument (the caller pushes 0x20): the search
   always runs with AI_FIND_RANGE, and the argument is ignored. */
uint8_t CC_STDCALL S4R_CAIAgentAttack_FindNodeNear(void *node, uint32_t range, int32_t *out)
{
    (void)range;
    *out = 0;
    int32_t x = 0;
    int32_t y = 0;
    if (!FUN_00514A30_Position(node, &x, &y))
        return 0;
    uint32_t mask = AI_SEARCH_MASK_TABLE[NodesField<uint32_t>(node, 0x38) & 0xF];
    int32_t found[2] = {0, 0};
    if (FUN_0051DA40_Search(found, x, y, AI_FIND_RANGE, mask))
        *out = found[0];
    return *out > 0 ? 1 : 0;
}

/* 0x503EE0 (ret 0, thiscall): ProcessNodes. Walks the owner's list (+0xCC); the nodes with the mode 4 whose key (slot 4
   with 2) is above 0 are handled, the others are removed. A handled node with its +0x37 of 2 is drawn against the game
   tick (one draw: its value (0x7F range) plus its last time plus 0xB9 must be below the tick, else it is skipped). Its
   target comes from FindNodeNear (the node's id value) or else from the agent's target player; a target of 0 or below
   removes the node. Otherwise its order (slot 8, 4, target, 0) is given unless the node already holds the target with
   the mode 4, no bit 0x4000000 and a last time less than 1000 ticks before. The result is the number of nodes handled
   (the removed ones are not counted). */
int32_t CC_THISCALL S4R_CAIAgentAttack_ProcessNodes(CAIAgentAttack *self)
{
    uint32_t now = AI_GAME_TICK;
    void *owner = self->owner;
    SAIOwnerIterator it;
    BeginOwnerList(&it, owner);
    int32_t handled = 0;
    for (;;) {
        bool more = it.Next();
        while (more && (it.cur->flags & AI_NODE_MODE_MASK) != AI_NODE_MODE_MODE4)
            more = it.Next();
        if (!more)
            return handled;

        SAIOwnerNode *node = it.cur;
        int32_t key = static_cast<int32_t>(AI_NODE_KEY(node, AI_NODE_KEY_ARG));
        if (key <= 0) {
            RemoveOwnerNode(owner, node);
            continue;
        }

        ++handled;
        int32_t x = 0;
        int32_t y = 0;
        FUN_00514A30_Position(node, &x, &y);
        if (node->kind37 == AI_NODE_KIND_DRAWN) {
            uint32_t *gen = AI_RANDOM_BLOCK;
            gen[1] += 1;
            gen[0] = gen[0] * 0x6C078965u + 1;
            uint32_t draw = (gen[0] >> 16) & 0x7F;
            if (draw + node->lastTime + AI_NODE_DRAW_BASE >= now)
                continue;
        }

        int32_t found = 0;
        int32_t target = S4R_CAIAgentAttack_FindNodeNear(node, AI_FIND_RANGE, &found) ? found
                                                                    : static_cast<int32_t>(self->targetPlayer);
        if (target <= 0) {
            --handled;
            RemoveOwnerNode(owner, node);
            continue;
        }
        bool notified = (node->flags & AI_NODE_MODE_MASK) == AI_NODE_MODE_MODE4 &&
                        node->id == static_cast<uint32_t>(target) &&
                        (node->flags & AI_NODE_FLAG_NOTIFIED) == 0 &&
                        now < node->lastTime + AI_NODE_NOTIFY_WAIT;
        if (!notified)
            AI_NODE_ORDER(node, AI_NODE_ORDER_NOTIFY, static_cast<uint32_t>(target), 0);
    }
}
