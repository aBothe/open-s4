/**
 * @file CAIAgentAttack_Nodes.cpp
 * @brief CAIAgentAttack
 * @details
 *   `src/game/ai/CAIAgentAttack_Nodes.cpp` (CAIAgentAttack's node lists)
 *   the owner's node lists: AssignAttackers 0x503B00 is original (not rebuilt, BUGS.md 111: the rebuild keeps the original code until the user decides; the callers call it through FUN_00503B00_AssignAttackers in AIConstants.hpp), CountMode3Nodes 0x503CF0 (ret 0: the mode 3 nodes, -1 when one has +0x37 of 2), RemoveNodesOfMode 0x503D50 (ret 4: the nodes whose (flags >> 4) & 0xFF is the mode go to 0x513E90), NotifyMode3Nodes 0x503DB0 (ret 0: the mode 3 nodes get the order (slot 8: 4, target player, 0)), FindNodeNear 0x503E60 (stdcall, ret 0xC: the position 0x514A30, the search 0x51DA40 with range 0x20 (the original never reads its range argument) and the mask 0x807724 of (flags & 0xF)), ProcessNodes 0x503EE0 (ret 0: walks the list 2 for mode 4 nodes: a key of 0 or less removes the node; a handled node with +0x37 of 2 takes one draw (the value below 0x80, plus its last time, plus 0xB9, below the tick, else it is skipped); the target from FindNodeNear or the agent's; an order (slot 8: 4, target, 0) unless the node holds the target with no bit 0x4000000 and was changed less than 1000 ticks before). Checked (2026-12-10, milestone 3): checkrets; in Vikings 1 with the test-only mutations, CountMode3Nodes and RemoveNodesOfMode ran with no exception line. Not reached: ProcessNodes, NotifyMode3Nodes and FindNodeNear (the tests never got a count above 0 for them).
 */

/*
 * CAIAgentAttack_Nodes.cpp - the node list helpers of CAIAgentAttack (CAIAgentAttack.hpp): CountMode3Nodes (0x503CF0),
 * RemoveNodesOfMode (0x503D50), NotifyMode3Nodes (0x503DB0), FindNodeNear (0x503E60, stdcall) and ProcessNodes (0x503EE0).
 * AssignAttackers (0x503B00) is not rebuilt: its unbounded heap insert in a fixed frame cannot be reproduced safely
 * (BUGS.md 111); the callers use the original through FUN_00503B00_AssignAttackers (AIConstants.hpp).
 *
 * The owner's lists: the owner (agent+0x24) has its node lists at owner+0x5C (the base of the iterators: bucket 2, the
 * list head at owner+0xCC, chained by +0x24; SAIOwnerIterator.hpp). The nodes are SAIOwnerNode (SAIOwnerNode.hpp).
 * The original functions that stay original: 0x514FC0 and 0x514FE0 (the iterator, in SAIOwnerIterator.hpp), 0x513E90
 * (remove a node from the owner's list: the owner is this, the node the argument), 0x514A30 (the packed position of a
 * node by its id word), 0x51DA40 (the search of objects near a position with a mask).
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/agents/CAIAgentAttack.hpp"
#include "game/ai/SAIOwnerIterator.hpp"
#include "game/ai/SAIOwnerNode.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::agents::CAIAgentAttack;
using game::ai::SAIOwnerIterator;
using game::ai::SAIOwnerNode;

/* the original's functions called here (see the header comment) */
#define FUN_00513E90_RemoveNode  ((void (CC_THISCALL *)(void *owner, void *node))0x00513E90)

/* the node kinds and flags of the lists (the original's values) */
#define AI_NODE_MODE_MASK        0xFF0    /* the mode bits of the flags (the mode is the value >> 4) */
#define AI_NODE_MODE_MODE3       0x30     /* the mode 3 nodes */
#define AI_NODE_MODE_MODE4       0x40     /* the mode 4 nodes (the processed ones) */
#define AI_NODE_FLAG_NOTIFIED    0x4000000 /* the flag that a node was notified (not sent again in the call) */
#define AI_NODE_NOTIFY_WAIT      0x3E8    /* 1000 ticks after the last change */
#define AI_NODE_DRAW_BASE        0xB9     /* the draw's base (plus the random value below 0x80 and the last time) */
#define AI_NODE_KIND_DRAWN       2        /* +0x37: the nodes that are drawn against the time */
#define AI_NODE_ORDER_NOTIFY     4        /* the mode of the notify order (slot 8) */
#define AI_NODE_KEY_ARG          2        /* the argument of the key (slot 4) */
#define AI_FIND_RANGE            0x20     /* the search range of FindNodeNear */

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

namespace game::ai::agents {
/* 0x503CF0 (ret 0, thiscall): CountMode3Nodes. Counts the nodes of the owner's list with the mode 3 (flags & 0xFF0 == 0x30).
   A counted node whose +0x37 is 2 gives -1 at once; otherwise the count is the result. */
int32_t CAIAgentAttack::CountMode3Nodes()
{
    int32_t count = 0;
    SAIOwnerIterator it;
    BeginOwnerList(&it, this->owner);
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
} /* namespace game::ai::agents */

int32_t CC_THISCALL S4R_CAIAgentAttack_CountMode3Nodes(CAIAgentAttack *self)
{
    return self->CountMode3Nodes();
}

namespace game::ai::agents {
/* 0x503D50 (ret 4, thiscall, one argument: the mode): RemoveNodesOfMode. Every node of the owner's list whose mode
   ((flags >> 4) & 0xFF) is the argument is removed from the list (0x513E90, this = the owner). */
void CAIAgentAttack::RemoveNodesOfMode(uint32_t mode)
{
    void *owner = this->owner;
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
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentAttack_RemoveNodesOfMode(CAIAgentAttack *self, uint32_t mode)
{
    self->RemoveNodesOfMode(mode);
}

namespace game::ai::agents {
/* 0x503DB0 (ret 0, thiscall): NotifyMode3Nodes. Every node with the mode 3 is counted and its order (slot 8, 4, the
   agent's target player, 0) is given. Returns the count. */
int32_t CAIAgentAttack::NotifyMode3Nodes()
{
    int32_t count = 0;
    SAIOwnerIterator it;
    BeginOwnerList(&it, this->owner);
    while (it.Next()) {
        while ((it.cur->flags & AI_NODE_MODE_MASK) != AI_NODE_MODE_MODE3) {
            if (!it.Next())
                return count;
        }
        ++count;
        AI_NODE_ORDER(it.cur, AI_NODE_ORDER_NOTIFY, this->targetPlayer, 0);
    }
    return count;
}
} /* namespace game::ai::agents */

int32_t CC_THISCALL S4R_CAIAgentAttack_NotifyMode3Nodes(CAIAgentAttack *self)
{
    return self->NotifyMode3Nodes();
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
    game::map::CellCoord at = {0, 0};
    if (!S4R_CAITaskForce_FirstMemberPosition(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(node), &at.x, reinterpret_cast<int32_t *>(&at.y)))
        return 0;
    uint32_t mask = AI_SEARCH_MASK_TABLE[NodesField<uint32_t>(node, 0x38) & 0xF];
    int32_t found[2] = {0, 0};
    if (S4R_AIMapCell_NearestSameCount_51DA40(found, static_cast<int32_t>(at.x), static_cast<int32_t>(at.y), AI_FIND_RANGE, mask))
        *out = found[0];
    return *out > 0 ? 1 : 0;
}

namespace game::ai::agents {
/* 0x503EE0 (ret 0, thiscall): ProcessNodes. Walks the owner's list (+0xCC); the nodes with the mode 4 whose key (slot 4
   with 2) is above 0 are handled, the others are removed. A handled node with its +0x37 of 2 is drawn against the game
   tick (one draw: its value (0x7F range) plus its last time plus 0xB9 must be below the tick, else it is skipped). Its
   target comes from FindNodeNear (the node's id value) or else from the agent's target player; a target of 0 or below
   removes the node. Otherwise its order (slot 8, 4, target, 0) is given unless the node already holds the target with
   the mode 4, no bit 0x4000000 and a last time less than 1000 ticks before. The result is the number of nodes handled
   (the removed ones are not counted). */
int32_t CAIAgentAttack::ProcessNodes()
{
    uint32_t now = AI_GAME_TICK;
    void *owner = this->owner;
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
        game::map::CellCoord at = {0, 0};
        S4R_CAITaskForce_FirstMemberPosition(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(node), &at.x, reinterpret_cast<int32_t *>(&at.y));
        if (node->kind37 == AI_NODE_KIND_DRAWN) {
            uint32_t draw = AIRandom().Next() & 0x7F;
            if (draw + node->lastTime + AI_NODE_DRAW_BASE >= now)
                continue;
        }

        int32_t found = 0;
        int32_t target = S4R_CAIAgentAttack_FindNodeNear(node, AI_FIND_RANGE, &found) ? found
                                                                    : static_cast<int32_t>(this->targetPlayer);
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
} /* namespace game::ai::agents */

int32_t CC_THISCALL S4R_CAIAgentAttack_ProcessNodes(CAIAgentAttack *self)
{
    return self->ProcessNodes();
}
