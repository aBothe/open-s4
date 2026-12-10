/* game/ai/SAIOwnerNode.hpp - SAIOwnerNode: a node of the owner's lists (the owner is a player's AI object; its list of
   attack nodes is the bucket 2 at owner+0xCC, chained by +0x24). A node is an object with a vtable: slot 4 gives its key
   (called with 2), slot 8 is the order (called with a mode, a value and 0). Only the fields that the attack family reads
   are named; the rest of the object is not known yet. Namespace game::ai. */
#ifndef S4R_SAIOWNERNODE_HPP
#define S4R_SAIOWNERNODE_HPP

#include "msvc6.h"

namespace game::ai {
struct SAIOwnerNode {
    const void     *vtable;          /* +0x00 */
    uint32_t        reserved04;      /* +0x04: not read by the attack family */
    uint32_t        type;            /* +0x08: 5 for the candidates of 0x503B00 */
    int32_t         active;          /* +0x0C: the list iterator (0x514FE0) skips the nodes whose value is not above 0 */
    uint16_t       *idPointer;       /* +0x10: a pointer to the id word (read by 0x514A30, not by the attack family) */
    uint8_t         reserved14[0x10];/* +0x14 to +0x23: not read by the attack family */
    SAIOwnerNode   *next;            /* +0x24: the next node of the list */
    uint8_t         reserved28[0x04];/* +0x28 to +0x2B: not read by the attack family */
    void           *squadLink;       /* +0x2C: a node the squad tick (0x506F80, 0x506E20, 0x506F00) reads and sets; not read by the attack family */
    uint8_t         reserved30[0x07];/* +0x30 to +0x36: not read by the attack family */
    uint8_t         kind37;          /* +0x37: 2 for a node that is drawn against the time (0x503CF0, 0x503EE0); 4 for the squad tick's draws */
    uint32_t        flags;           /* +0x38: the mode is (flags & 0xFF0) >> 4 (0x30 and 0x40 are used here); bit 0x4000000 */
    uint32_t        id;              /* +0x3C: the target id of the node (compared with the value in 0x503EE0) */
    uint32_t        reserved40;      /* +0x40: not read by the attack family */
    uint32_t        lastTime;        /* +0x44: the game tick of the last change (the call waits 1000 ticks after it) */
    uint32_t        squadTime;       /* +0x48: the game tick the squad tick compares with (kind 4 nodes; not read by the attack family) */
    uint32_t        waitTime;        /* +0x4C: the game tick the Dark Tribe's gardeners (0x504F40) wait for (the time, or the time + 12 * distance) */
};
}
static_assert(offsetof(game::ai::SAIOwnerNode, waitTime) == 0x4C, "SAIOwnerNode layout");

static_assert(offsetof(game::ai::SAIOwnerNode, vtable) == 0x00, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, type) == 0x08, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, active) == 0x0C, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, idPointer) == 0x10, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, next) == 0x24, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, kind37) == 0x37, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, flags) == 0x38, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, id) == 0x3C, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, lastTime) == 0x44, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, squadLink) == 0x2C, "SAIOwnerNode layout");
static_assert(offsetof(game::ai::SAIOwnerNode, squadTime) == 0x48, "SAIOwnerNode layout");

/* the slots of a node (the original's virtual calls): slot 4 gives the key, slot 8 is the order (three arguments) */
#define AI_NODE_KEY(node, arg)  ((uint32_t (CC_THISCALL *)(void *, uint32_t))VFUNC((node), 4))((node), (arg))
#define AI_NODE_ORDER(node, a, b, c) \
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))VFUNC((node), 8))((node), (a), (b), (c))
#define AI_NODE_SLOT2(node, arg) \
    ((void (CC_THISCALL *)(void *, uint32_t))VFUNC((node), 2))((node), (arg))

#endif
