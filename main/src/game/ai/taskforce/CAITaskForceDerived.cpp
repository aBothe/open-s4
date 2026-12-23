/**
 * @file CAITaskForceDerived.cpp
 * @brief CAITaskForceDerived (namespace game::ai::taskforce): the derived task force base
 * @details
 *   SetCurrent (0x516130, vtable slot 11 of the derived families): stores the argument at +0x50, then ClearTargets (0x515C30),
 *   returns true (thiscall, ret 4).
 *   Slot8 (0x516D20, thiscall, three stack arguments, ret 0xC): the shared kind test of the derived vtables (0x5F7844, 0x5F78BC,
 *   0x5F7934, 0x5F7880, 0x5F78F8): it calls 0x514C50 and slot 11 (-1), resets the state bytes and timers, and returns true for
 *   kinds 0 and 6 (kind 6 sets +0x35 = 0x6A, +0x37 = 7).
 *   TimedRetarget (0x516DD0, vtable slot 10 of the derived families): before the AI clock's nextTime60 it runs RunSubState
 *   (0x516260). Otherwise it builds the candidate kinds from the owner's player record (0x805F50 + owner * 0x17C), walks the
 *   child list with 0x51D380, asks the virtual slots 12 and 13, and on success calls 0x5081A0 and draws the next time (0..31).
 *   PostFlagAtTarget (0x517720, thiscall, ret 4): the first child's id is placed at the target through PostPlaceEvent (0x5085F0).
 *   HeadCell (0x5177A0, plain ret): the table-B value of the first child's cell, 0 for an empty list.
 *   SubStep (0x5177D0, plain ret): with a positive target count and a changed head cell, the route is passed to SetCurrent.
 *   Route (0x517750, thiscall, ret 4): -1 for a bad target or head value; otherwise the nearest cell of the head's kind from the
 *   target's position (0x508AB0), using game::ai::AIMapCell::NearestKind (0x508D50, ring 15 search of table B).
 *   The Priests classes derive from this class; the Manakopters and the Shamans derive from CAITaskForce.
 *   Callees not rebuilt: 0x51D380, 0x5081A0, 0x515C60, 0x515C30 (ClearTargets) and 0x516260 (RunSubState).
 */
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIRandomTable.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"

namespace game::ai::taskforce {

namespace {

/* the player record P of an owner p at 0x805F50 + p * 0x17C (AI_PLAYER_RECORD_TABLE): its candidate gate at +0x20, the kind
   mask at +0x24 and the parameter at +0x28 */
constexpr uint32_t kRecordGate = 0x20;
constexpr uint32_t kRecordKinds = 0x24;
constexpr uint32_t kRecordParam = 0x28;

/* an object's packed position is at +0x18 (x low, y high) */

/* the radius that 0x51D380 counts the objects in */
constexpr uint32_t kCountRadius = 0x14;

/* the clock delays: no candidate waits 0x1E ticks; a success waits 0x2D plus a random 0..31 */
constexpr uint32_t kNoCandidateDelay = 0x1E;
constexpr uint32_t kSuccessDelay = 0x2D;

/* the helpers that stay unrebuilt, called at their original addresses (the same argument pushes as the original) */
#define FUN_0051D380_Fill ((void (CC_CDECL *)(CAINearbyCounts *out, uint32_t x, uint32_t y, uint32_t radius, uint32_t owner))0x0051D380)

} /* namespace */

/* 0x5081A0 (cdecl, three stack arguments; ret 0): SendResult (see the header). */
void CAITaskForceDerived::SendResult(uint32_t id, int32_t a, int32_t b)
{
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr)
        return;
    if (object->kind != game::simulation::ObjectKind::Settler)
        return;
    if (!object->HasFlag(game::simulation::ObjectFlags::Bit25))
        return;
    if (object->type != 0x2D)
        return;

    uint32_t record[9] = {};
    record[0] = 0x005C2524;
    record[1] = 3;
    record[2] = static_cast<uint32_t>(a);
    record[3] = object->Player();
    record[4] = 0;
    record[5] = static_cast<uint32_t>(b);
    record[8] = 0;
    reinterpret_cast<void(CC_THISCALL *)(void *, const uint32_t *)>(VFUNC(static_cast<void *>(object), 20))(object, record);
}

/* 0x516DD0 (vtable slot 10): see the header. The clock is read once; the candidate loop runs over the child list. */
void CAITaskForceDerived::TimedRetarget() {
    const uint32_t now = AI_GAME_TICK;
    if (now < nextTime60) {
        reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this)->RunSubState();
        return;
    }

    /* the owner is the low nibble of flags; its player record gives the kinds that are candidates */
    const uint32_t owner = flags & 0xF;
    uint8_t *record = *reinterpret_cast<uint8_t *const *>(AI_PLAYER_RECORD_TABLE + owner * AI_PLAYER_RECORD_STRIDE);
    int32_t mask = 0;
    if (*reinterpret_cast<const uint32_t *>(record + kRecordGate) == 0) {
        const uint32_t kinds = *reinterpret_cast<const uint32_t *>(record + kRecordKinds);
        const uint32_t param = *reinterpret_cast<const uint32_t *>(record + kRecordParam);
        for (uint32_t bit = 0; bit < 8; ++bit) {
            if (kinds & (1u << bit)) {
                if (game::ai::S4R_AIRandomTable_Lookup_4B7280(static_cast<int32_t>(owner), static_cast<int32_t>(bit),
                                                              static_cast<int32_t>(param))) {
                    mask |= static_cast<int32_t>(1u << bit);
                }
            }
        }
    }

    /* the candidate loop over the child list: each member is an object id (a word at its start); its position goes to 0x51D380,
       the member's kind test is slot 12 (the counts and the mask), and slot 13 is asked with the answer, the position and 0 */
    CAITaskForceMember *child = childHead;
    while (child != nullptr) {
        const uint32_t id = child->id;
        const uint32_t nibble = flags & 0xF;
        const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(object->pos));
        const uint32_t x = packed & 0xFFFF;
        const int32_t y = static_cast<int32_t>(packed) >> 16;

        CAINearbyCounts counts;
        FUN_0051D380_Fill(&counts, x, static_cast<uint32_t>(y), kCountRadius, nibble);

        const int32_t first = ((int32_t(CC_THISCALL *)(void *, const CAINearbyCounts *, int32_t))VFUNC(this, 12))(this, &counts, mask);
        if (first >= 0) {
            const int32_t second =
                ((int32_t(CC_THISCALL *)(void *, int32_t, uint32_t, int32_t, int32_t))VFUNC(this, 13))(this, first, x, y, 0);
            if (second >= 0) {
                SendResult(id, first, second);
                /* the random step (the AI generator, its draw is the upper 16 bits of the new seed), low five bits */
                const uint32_t draw = AIRandom().Next() & 0x1F;
                nextTime60 = now + kSuccessDelay + draw;
                reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this)->RunSubState();
                return;
            }
        }
        child = child->next;
    }

    /* no candidate */
    nextTime60 = now + kNoCandidateDelay;
    reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this)->RunSubState();
}

} /* namespace game::ai::taskforce */

/* 0x5081A0: thunk to CAITaskForceDerived::SendResult (cdecl, three stack arguments; ret 0) */
void CC_CDECL S4R_CAITaskForceDerived_SendResult(uint32_t id, int32_t a, int32_t b) {
    game::ai::taskforce::CAITaskForceDerived::SendResult(id, a, b);
    /* not a tail call: a jump at the end would hide this plain ret from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CAITaskForceDerived_TimedRetarget_516DD0(game::ai::taskforce::CAITaskForceDerived *self) {
    self->TimedRetarget();
    /* not a tail call: a jump at the end would hide this slot's plain ret from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
