/**
 * @file CAIAgentDarkTribeDarkGardeners.cpp
 * @brief CAIAgentDarkTribeDarkGardeners
 * @details
 *   `src/game/ai/CAIAgentDarkTribeDarkGardeners.cpp` (with `CAIAgentDarkTribeDarkGardeners.hpp`)
 *   the Dark Tribe's dark gardeners agent (vtable 0x5F7238). Its constructor is stored inline in 0x511040 (original, the vtable store at 0x511099), so it is not rebuilt. Rebuilt: the deleting destructor (0x5113C0), the body (0x5113E0) and the tick (slot 1, 0x504F40: the list at owner+0xDC, the wait time at the node's +0x4C, the reset path, the order (slot 8) with 5). Kept as calls: 0x514A30 (position), 0x5093F0 (unpack), 0x5080A0 (distance) and the virtual calls of the owner's object at +0x414 (slots 2 and 3, stdcall). No draws. Load and Save are the base's. Checked: build, checkrets (1269 hooks, 0 mismatches), the seed check (Romans 1, the milestone's hooks left out: 84 of 84 trace lines identical), in game: Romans 1 (1269 of 1269 installed), Dark Tribe mission 2 (`dark02.map`): the tick runs (temporary hit log, removed); the order and the reset path were not reached in 25 s (not run).
 */

/*
 * CAIAgentDarkTribeDarkGardeners.cpp - CAIAgentDarkTribeDarkGardeners (CAIAgentDarkTribeDarkGardeners.hpp), the dark gardeners
 * agent of the Dark Tribe's AI (vtable 0x5F7238). Rebuilt: the deleting destructor (0x5113C0), the body (0x5113E0) and the tick
 * (slot 1, 0x504F40). The constructor is inline in 0x511040 (original), so it is not rebuilt.
 *
 * The tick (0x504F40, ret 8; arg1 is the game time T, arg2 is not read) walks the owner's list at +0xDC (the gardeners). A node
 * with no count gets slot 2 with 1. Otherwise its position is read (0x514A30; the result is not used). The node is eligible when
 * its flag 0x4000000 is clear, its waitTime (+0x4C) is not zero and waitTime + 1000 is above T, and the flags' 0xFF0 part is
 * 0x50. An eligible node waits when waitTime + 250 or lastTime + 250 is above T. The others go to the "reset" path: the flag
 * 0x4000000 is cleared, waitTime is set to T, and the owner's object at +0x414 is asked for a value (slot 3). Eligible nodes
 * use the node's id (0x3C): its position x (low word) and y (high word) go to 0x5093F0 (range 10); when that gives zero, the
 * object's slot 2 is asked for the id's value, and when that is not above zero the reset path runs. The order (slot 8) is
 * (5, the packed position, 0). The reset path's order uses the value of slot 3 and moves waitTime to T + 12 * distance when the
 * distance to the node's position is above 5.
 * No random draw: the generator is not used.
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeDarkGardeners.hpp"
#include "game/ai/SAIOwnerNode.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeDarkGardeners;
using game::ai::SAIOwnerNode;

namespace game::ai::darktribe {

#define AI_DT_GARDENERS_OBJECT      0x414       /* owner+0x414: the object asked for the values (stdcall virtuals: slot 2 with the id, slot 3) */
#define AI_DT_GARDENERS_FLAG_WAIT   0x4000000   /* the node's flag 0x4000000 (cleared by the reset path) */
#define AI_DT_GARDENERS_KIND        0x50        /* the flags' 0xFF0 part an eligible node has */
#define AI_DT_GARDENERS_WAIT_BASE   1000        /* the wait of a node: waitTime + 1000 must not be above T */
#define AI_DT_GARDENERS_WAIT_STEP   250         /* the eligible node: waitTime + 250 and lastTime + 250 must not be above T */
#define AI_DT_GARDENERS_DIST_LIMIT  5           /* a distance above 5 moves waitTime */
#define AI_DT_GARDENERS_DIST_STEP   12         /* waitTime = T + 12 * distance */
#define AI_DT_GARDENERS_RANGE       10          /* the range of 0x5093F0 */
#define AI_DT_GARDENERS_ORDER_KIND  5           /* the order's mode (slot 8) */

/* 0x5113E0 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CAIAgentDarkTribeDarkGardeners::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}

/* 0x5113C0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeDarkGardeners *CAIAgentDarkTribeDarkGardeners::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the object's virtual calls (stdcall: the object is the first argument; slot 2 takes an id, slot 3 takes nothing more) */
static uint32_t GardenersValueOfId(void *obj, uint32_t id)
{
    return reinterpret_cast<uint32_t (CC_STDCALL *)(void *, uint32_t)>(VFUNC(obj, 2))(obj, id);
}
static uint32_t GardenersValueOfObject(void *obj)
{
    return reinterpret_cast<uint32_t (CC_STDCALL *)(void *)>(VFUNC(obj, 3))(obj);
}

/* the reset path (0x50507F): the flag 0x4000000 is cleared, waitTime is the time, and the object's value (slot 3) gives the
   order when it is above zero: the value's low word and high word go through 0x5093F0 and the distance to the node's position
   (the 0x514A30 pair pa, pb) moves waitTime. The order is (5, value, 0). */
static void GardenersReset(SAIOwnerNode *node, void *owner, uint32_t time, const game::map::CellCoord &at)
{
    node->flags = node->flags & ~AI_DT_GARDENERS_FLAG_WAIT;
    node->waitTime = time;
    void *obj = *reinterpret_cast<void **>(static_cast<uint8_t *>(owner) + AI_DT_GARDENERS_OBJECT);
    uint32_t value = GardenersValueOfObject(obj);
    if (static_cast<int32_t>(value) <= 0)
        return;
    game::map::CellCoord target = game::map::CellCoord::FromPacked(value);
    FUN_005093F0_Unpack(&target.x, &target.y, AI_DT_GARDENERS_RANGE);
    int32_t dist = S4R_AIMapCell_Distance_5080A0(static_cast<int32_t>(target.x - at.x), static_cast<int32_t>(target.y - at.y));
    if (dist > AI_DT_GARDENERS_DIST_LIMIT)
        node->waitTime = time + AI_DT_GARDENERS_DIST_STEP * static_cast<uint32_t>(dist);
    AI_NODE_ORDER(node, AI_DT_GARDENERS_ORDER_KIND, value, 0);
}

/* 0x504F40 (slot 1, ret 8, thiscall; arg1 is the game time T, arg2 is not read). Returns 0. */
uint32_t CAIAgentDarkTribeDarkGardeners::Tick(uint32_t time, uint32_t arg2)
{
    (void)arg2;
    void *owner = this->owner;
    SAIOwnerNode *node = *reinterpret_cast<SAIOwnerNode **>(static_cast<uint8_t *>(owner) + AI_OWNER_LIST_GARDENERS);
    while (node != nullptr) {
        SAIOwnerNode *next = node->next;
        if (node->active <= 0) {
            AI_NODE_SLOT2(node, 1);
            node = next;
            continue;
        }
        game::map::CellCoord at = {0, 0};
        S4R_CAITaskForce_FirstMemberPosition(reinterpret_cast<game::ai::taskforce::CAITaskForce *>(node), &at.x, reinterpret_cast<int32_t *>(&at.y));   /* the result is not used by the original */

        bool eligible = !(node->flags & AI_DT_GARDENERS_FLAG_WAIT) && node->waitTime != 0 &&
                        (node->waitTime + AI_DT_GARDENERS_WAIT_BASE) > time &&
                        (node->flags & 0xFF0) == AI_DT_GARDENERS_KIND;
        if (!eligible) {
            GardenersReset(node, owner, time, at);
            node = next;
            continue;
        }
        if (node->waitTime + AI_DT_GARDENERS_WAIT_STEP > time || node->lastTime + AI_DT_GARDENERS_WAIT_STEP > time) {
            node = next;
            continue;
        }

        uint32_t id = node->id;
        game::map::CellCoord idPos = game::map::CellCoord::FromPacked(id);
        if (FUN_005093F0_Unpack(&idPos.x, &idPos.y, AI_DT_GARDENERS_RANGE) != 0) {
            AI_NODE_ORDER(node, AI_DT_GARDENERS_ORDER_KIND, static_cast<uint32_t>(static_cast<int>(idPos.Packed())), 0);
        } else {
            void *obj = *reinterpret_cast<void **>(static_cast<uint8_t *>(owner) + AI_DT_GARDENERS_OBJECT);
            uint32_t value = GardenersValueOfId(obj, id);
            if (static_cast<int32_t>(value) <= 0) {
                GardenersReset(node, owner, time, at);
            } else {
                game::map::CellCoord valuePos = game::map::CellCoord::FromPacked(value);
                FUN_005093F0_Unpack(&valuePos.x, &valuePos.y, AI_DT_GARDENERS_RANGE);   /* the result is not used by the original */
                AI_NODE_ORDER(node, AI_DT_GARDENERS_ORDER_KIND, static_cast<uint32_t>(static_cast<int>(idPos.Packed())), 0);   /* as the original: the order takes the id's unpacked position (the value's unpacking above is not used) */
            }
        }
        node = next;
    }
    return 0;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
void CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_DtorBody(CAIAgentDarkTribeDarkGardeners *self)
{
    self->DtorBody();
}

CAIAgentDarkTribeDarkGardeners *CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_DeletingDtor(CAIAgentDarkTribeDarkGardeners *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_Tick(CAIAgentDarkTribeDarkGardeners *self, uint32_t time, uint32_t arg2)
{
    return self->Tick(time, arg2);
}
