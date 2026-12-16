/* game/ai/taskforce/CAITaskForceDerived.cpp - CAITaskForceDerived (see CAITaskForceDerived.hpp). */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIRandomTable.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"

namespace game::ai::taskforce {

namespace {

/* the player record P of an owner p at 0x805F50 + p * 0x17C (AI_PLAYER_RECORD_TABLE): its candidate gate at +0x20, the kind
   mask at +0x24 and the parameter at +0x28 */
constexpr uint32_t kRecordGate = 0x20;
constexpr uint32_t kRecordKinds = 0x24;
constexpr uint32_t kRecordParam = 0x28;

/* the object table (an object pointer per id, 4 bytes each); an object's packed position is at +0x18 (x low, y high) */
constexpr uintptr_t kObjectTable = 0x00738A4C;
constexpr uint32_t kObjectPosition = 0x18;

/* the fill buffer size and its argument (0x14) that 0x51D380 is called with */
constexpr uint32_t kFillSize = 0x14;

/* the clock delays: no candidate waits 0x1E ticks; a success waits 0x2D plus a random 0..31 */
constexpr uint32_t kNoCandidateDelay = 0x1E;
constexpr uint32_t kSuccessDelay = 0x2D;

/* the helpers that stay unrebuilt, called at their original addresses (the same argument pushes as the original) */
#define FUN_0051D380_Fill ((void (CC_CDECL *)(void *buf, uint32_t x, uint32_t y, uint32_t size, uint32_t owner))0x0051D380)
#define FUN_005081A0_Result ((void (CC_CDECL *)(uint32_t id, int32_t a, int32_t b))0x005081A0)

} /* namespace */

/* 0x516DD0 (vtable slot 10): see the header. The clock is read once; the candidate loop runs over the child list. */
void CAITaskForceDerived::TimedRetarget() {
    const uint32_t now = AI_GAME_TICK;
    if (now < nextTime60) {
        S4R_CAITaskForceSquad_RunSubState(reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this));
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
       the member's kind test is slot 12 (the mask and the buffer), and slot 13 is asked with the answer, the position and 0 */
    uint8_t *child = childHead;
    while (child != nullptr) {
        const uint32_t id = *reinterpret_cast<const uint16_t *>(child);
        const uint32_t nibble = flags & 0xF;
        uint8_t *object = *reinterpret_cast<uint8_t *const *>(kObjectTable + 4 * id);
        const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + kObjectPosition);
        const uint32_t x = packed & 0xFFFF;
        const int32_t y = static_cast<int32_t>(packed) >> 16;

        uint8_t fill[kFillSize];
        FUN_0051D380_Fill(fill, x, static_cast<uint32_t>(y), kFillSize, nibble);

        const int32_t first = ((int32_t(CC_THISCALL *)(void *, void *, int32_t))VFUNC(this, 12))(this, fill, mask);
        if (first >= 0) {
            const int32_t second =
                ((int32_t(CC_THISCALL *)(void *, int32_t, uint32_t, int32_t, int32_t))VFUNC(this, 13))(this, first, x, y, 0);
            if (second >= 0) {
                FUN_005081A0_Result(id, first, second);
                /* the random step (the AI generator, its draw is the upper 16 bits of the new seed), low five bits */
                const uint32_t draw = AIRandom().Next() & 0x1F;
                nextTime60 = now + kSuccessDelay + draw;
                S4R_CAITaskForceSquad_RunSubState(reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this));
                return;
            }
        }
        child = *reinterpret_cast<uint8_t *const *>(child + AI_TF_CHILD_NEXT_OFF);
    }

    /* no candidate */
    nextTime60 = now + kNoCandidateDelay;
    S4R_CAITaskForceSquad_RunSubState(reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(this));
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceDerived_TimedRetarget_516DD0(game::ai::taskforce::CAITaskForceDerived *self) {
    self->TimedRetarget();
    /* not a tail call: a jump at the end would hide this slot's plain ret from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
