/**
 * @file CAITaskForceEx.cpp
 * @brief CAITaskForceEx (namespace game::ai::taskforce): the scalar destructor body shared by the task forces
 * @details
 *   ScalarDtor (0x50CB70, vtable 0x5F6988 slot 2, thiscall, ret 4): stores the CAITaskForceEx vtable, runs
 *   CAITaskForce::DtorBody and frees the object when bit 0 of the flags is set. This is the shared body of the derived
 *   destructors (the Priests variants, the Shamans, the Manakopters, the Dark Gardeners and the war machines).
 *   Not hit in the test maps.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/astar/AStarTiling.hpp"

namespace {
/* the 0x58-byte result that AStarTiling::FindPath fills, as the route reads it: the count at +0xC, the ring index at +0x10 and
   the ring of 16 dwords at +0x14 (FindPath keeps the index in 0..15). The bytes not read by the route are not named. */
struct RouteResult {
    uint32_t minusOne;   /* +0x00: -1 at the start of the search */
    uint32_t cost;       /* +0x04 */
    uint32_t visits;     /* +0x08 */
    uint32_t count;      /* +0x0C: the number of path entries (0 .. 16) */
    uint32_t index;      /* +0x10: the ring index of the last entry (0 .. 15) */
    uint32_t ring[16];   /* +0x14: the path entries */
    uint8_t  flag;       /* +0x54 */
    uint8_t  pad[3];
};
static_assert(sizeof(RouteResult) == 0x58, "the FindPath result is 0x58 bytes");
} /* namespace */

namespace game::ai::taskforce {

/* 0x50CB70 (thiscall, ret 4), vtable slot 2: writes this vtable, runs the base body, frees the object when flags & 1. */
CAITaskForceEx *CAITaskForceEx::ScalarDtor(uint32_t flags) {
    vtable = VTBL_CAITaskForceEx;
    DtorBody();
    if (flags & 1)
        game_delete(static_cast<CAITaskForce *>(this));
    return this;
}

/* 0x515C40 (thiscall, ret 0): pops the first queued target. See the header. */
void CAITaskForceEx::PopTarget() {
    target[0] = target[1];
    target[1] = target[2];
    target[2] = -1;
}

/* 0x516080 (thiscall, no arguments, ret 0; returns al): the route. See the header. The listing: ClearTargets (0x515C30) and
   ResolveTarget (0x515FD0, bool) first; the child list's first member gives the id (its word at +0), the object's packed position
   (0x5082E0) is the start; FindPath (0x518730) runs with the goal position50, the result buffer and (flags & 0xF) | 0x80. The
   copy walks the ring backwards from the index: each step takes the entry, and while the count is above zero the count drops
   and the index moves back (and 15 with the mask); three entries at most go to target[0..2]. The result buffer is a local, so the
   count and index written back by the original are not kept. */
bool CAITaskForceEx::Route() {
    S4R_CAITaskForceDerived_ClearTargets_515C30(this);
    if (!S4R_CAITaskForceDerived_ResolveTarget_515FD0(this))
        return false;
    CAITaskForceMember *member = childHead;
    if (member == nullptr)
        return false;
    const game::map::MapPosition start = game::ai::ObjectPackedPosition(member->id);
    const uint32_t flagBits = (static_cast<uint32_t>(flags) & 0xFu) | 0x80u;
    RouteResult result{};
    if (game::astar::AStarTiling::FindPath(start, game::map::MapPosition(position50),
                                           reinterpret_cast<uint8_t *>(&result), flagBits) == 0)
        return false;

    int32_t count = static_cast<int32_t>(result.count);
    uint32_t index = result.index;
    uint32_t k = 0;
    if (count > 0) {
        do {
            const int32_t value = static_cast<int32_t>(result.ring[index]);
            if (count > 0) {
                --count;
                index = (index - 1u) & 0xFu;
            }
            target[k] = value;
            ++k;
        } while (k < 3u && count > 0);
    }
    return true;
}

} /* namespace game::ai::taskforce */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForceEx *r = reinterpret_cast<game::ai::taskforce::CAITaskForceEx *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x516080 (thiscall, ret 0; bool) */
bool CC_THISCALL S4R_CAITaskForceEx_Route_516080(game::ai::taskforce::CAITaskForceEx *self) {
    bool r = self->Route();
    /* not a tail call: keeps the ret 0 of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x515C40 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForceEx_PopTarget(game::ai::taskforce::CAITaskForce *self) {
    static_cast<game::ai::taskforce::CAITaskForceEx *>(self)->PopTarget();
    S4R_NO_TAIL_JUMP();
}
