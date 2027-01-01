/**
 * @file CAIAgentDarkTribeRecruitment.cpp
 * @brief CAIAgentDarkTribeRecruitment
 * @details
 *   `src/game/ai/CAIAgentDarkTribeRecruitment.cpp` (with `CAIAgentDarkTribeRecruitment.hpp`)
 *   the Dark Tribe's recruitment agent (vtable 0x5F7208). Constructor inline in 0x511040 (store at 0x5110D9). Rebuilt: the deleting destructor (0x511420), the body (0x511440), the tick (slot 1, 0x504640: no draws; the counts of the player are read with 0x509690 and 0x508EE0, the values are set with 0x509730; the two discarded calls 0x508EE0(0x37) and 0x508AD0(0x31, 2) are kept) and the scale helper 0x5048E0 (cdecl, six arguments, `S4R_CAIAgentDarkTribeRecruitment_Scale`). Load and Save are the base's. Checked: build, checkrets, the seed check (84 of 84), in game: Romans 1 (1269 of 1269), Dark Tribe mission 2 (`dark02.map`): the tick runs (hit log); the tail (the value settings after the scale, the calls 0x509730 for the kinds 0x1D and 0x20) was not reached in 25 s; the cause was not checked (not run).
 */

/*
 * CAIAgentDarkTribeRecruitment.cpp - CAIAgentDarkTribeRecruitment (CAIAgentDarkTribeRecruitment.hpp), the recruitment agent
 * of the Dark Tribe's AI (vtable 0x5F7208). Rebuilt: the deleting destructor (0x511420), the body (0x511440), the tick (slot 1,
 * 0x504640) and its helper 0x5048E0 (Scale). The constructor is inline in 0x511040 (original), so it is not rebuilt.
 *
 * The tick (0x504640, ret 8; the two stack arguments are not read) draws nothing: the AI generator is not used. Its owner-side
 * calls are kept as calls: 0x509690 (the player's count), 0x508EE0 (the counts of the kinds 0x1D, 0x20, 0x34, 0x36, 0x37),
 * 0x508AD0 (kind 0x31 with 2, the result discarded) and 0x509730 (the values of the kinds 0x34, 0x36, 0x1D and 0x20).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeRecruitment.hpp"
#include "game/buildings/CBuildingLists.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeRecruitment;

namespace game::ai::darktribe {

/* 0x511440 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
CAIAgentDarkTribeRecruitment::~CAIAgentDarkTribeRecruitment()
{
}

/* 0x511420 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

/* clamp of the original's range checks (signed): the value is kept between lo and hi */
static int32_t RecruitClamp(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

/* 0x5048E0 (cdecl, six arguments, ret 0): the scale of the recruitment. valueA and valueB are ((factor * sum) >> 8) + offset, where
   factorA (or factorB) is clamped to +-0x1000 and offsetA (or offsetB) to +-0x400; cap is clamped to 0..0x400; the result
   is min(min(valueA, valueB), cap). */
int32_t CAIAgentDarkTribeRecruitment::Scale(int32_t sum, int32_t factorA, int32_t offsetA, int32_t factorB, int32_t offsetB, int32_t cap)
{
    const int32_t clampedFactorA = RecruitClamp(factorA, -0x1000, 0x1000);
    const int32_t clampedOffsetA = RecruitClamp(offsetA, -0x400, 0x400);
    const int32_t valueA = ((clampedFactorA * sum) >> 8) + clampedOffsetA;
    const int32_t clampedFactorB = RecruitClamp(factorB, -0x1000, 0x1000);
    const int32_t clampedOffsetB = RecruitClamp(offsetB, -0x400, 0x400);
    const int32_t valueB = ((clampedFactorB * sum) >> 8) + clampedOffsetB;
    const int32_t clampedCap = RecruitClamp(cap, 0, 0x400);
    const int32_t minimumAB = valueA < valueB ? valueA : valueB;
    return minimumAB < clampedCap ? minimumAB : clampedCap;
}

/* the game's values of the recruitment (the addresses are named by their use; the kinds' pairs are the scale's arguments) */
#define AI_RECRUIT_PLAYER_MIN   0x14                            /* the tick needs 20 units (0x509690) */
#define AI_RECRUIT_COUNT_MIN    0x32                            /* the tail adds to the values from 50 units */

/* 0x504640 (slot 1, ret 8, thiscall). Returns 1 when the player has fewer than 20 units (the tick does nothing), else 0.
   The arguments are not read. The sum = kind20Count + kind1DCount; the targets kind34Target and kind36Target are the scale minus
   kind34Count and kind36Count (clamped to 0..5) when the flag bit 28 (resp. 29) of the player's slot is clear and the sum is at
   least the floor. The time term: timeTerm = (timeFactor * kind1DCount + 0x80) >> 8 against kind20Count gives the values
   kind20Value (kind 0x20) and kind1DValue (kind 0x1D). Then 0x509730 sets the kind 0x34 and 0x36 targets; when the sum is below
   the record's P+0x14, the tail adds 4 to kind1DValue and (timeFactor * 4 + 0x80) >> 8 to kind20Value (from 50 units) and sets
   the kinds 0x1D and 0x20. */
uint32_t CAIAgentDarkTribeRecruitment::Tick(uint32_t unusedArg1, uint32_t unusedArg2)
{
    (void)unusedArg1;
    (void)unusedArg2;
    game::ai::sectors::CAIDarkTribeSectorAI *owner = this->owner;
    uint32_t p = owner->PlayerIndex();
    uint32_t count = static_cast<uint32_t>(game::ai::CAIMain::PlayerMana(static_cast<int32_t>(p)));
    if (count < AI_RECRUIT_PLAYER_MIN)
        return 1;
    uint32_t flags = AIPlayerSlotFlags(p);
    const CAIPlayerSettings &record = AIPlayerSettings(p);
    uint32_t kind1DCount = CAIMain::PlayerKindCount(p, 0x1D);
    uint32_t kind20Count = CAIMain::PlayerKindCount(p, 0x20);
    uint32_t kind34Count = CAIMain::PlayerKindCount(p, 0x34);
    uint32_t kind36Count = CAIMain::PlayerKindCount(p, 0x36);
    CAIMain::PlayerKindCount(p, 0x37);            /* the original's call, its result is not used */
    S4R_CBuildingLists_CountFor(p, 0x31, 2);         /* the original's call, its result is not used */
    int32_t sum = static_cast<int32_t>(kind20Count + kind1DCount);

    int32_t kind34Target = 0;
    int32_t kind36Target = 0;
    if (sum >= RecruitClamp(CAIAgentDarkTribeRecruitment::SumFloor(), 0, 0x3E8)) {
        if (!(flags & (1u << 28))) {
            int32_t scaled = Scale(sum, CAIAgentDarkTribeRecruitment::KindALimit(), CAIAgentDarkTribeRecruitment::KindAY(), CAIAgentDarkTribeRecruitment::KindAX2(),
                         CAIAgentDarkTribeRecruitment::KindAY2(), CAIAgentDarkTribeRecruitment::KindACap());
            kind34Target = RecruitClamp(scaled - static_cast<int32_t>(kind34Count), 0, 5);
        }
        if (!(flags & (1u << 29))) {
            int32_t scaled = Scale(sum, CAIAgentDarkTribeRecruitment::KindBLimit(), CAIAgentDarkTribeRecruitment::KindBY(), CAIAgentDarkTribeRecruitment::KindBX2(),
                         CAIAgentDarkTribeRecruitment::KindBY2(), CAIAgentDarkTribeRecruitment::KindBCap());
            kind36Target = RecruitClamp(scaled - static_cast<int32_t>(kind36Count), 0, 5);
        }
    }

    int32_t timeFactor = RecruitClamp(CAIAgentDarkTribeRecruitment::TimeFactor(), 0, 0x1000);
    int32_t kind20Value = 0;
    int32_t kind1DValue = 0;
    int32_t timeTerm = (timeFactor * static_cast<int32_t>(kind1DCount) + 0x80) >> 8;
    if (timeTerm < static_cast<int32_t>(kind20Count)) {
        if (timeFactor > 0) {
            int32_t remainder = static_cast<int32_t>(static_cast<int32_t>(kind20Count << 8) / timeFactor) - static_cast<int32_t>(kind1DCount);
            if (remainder >= 0)
                kind1DValue = remainder > 10 ? 10 : remainder;
        }
    } else {
        int32_t excess = timeTerm - static_cast<int32_t>(kind20Count);
        kind20Value = excess < 0 ? 0 : (excess > 10 ? 10 : excess);
    }

    uint32_t keyObjectId = owner->keyObjectId;
    CAIMain::SendKindValue(p, keyObjectId, 0x34, static_cast<uint32_t>(kind34Target));
    CAIMain::SendKindValue(p, keyObjectId, 0x36, static_cast<uint32_t>(kind36Target));

    /* the record's P+0x14 bounds the tail (signed compare, the original's jge) */
    int32_t recordBound = record.soldierLimitAbsolute;
    if (sum >= recordBound)
        return 0;
    if (static_cast<int32_t>(count) >= static_cast<int32_t>(AI_RECRUIT_COUNT_MIN)) {
        kind1DValue += 4;
        kind20Value += (timeFactor * 4 + 0x80) >> 8;
    }
    CAIMain::SendKindValue(p, keyObjectId, 0x1D, static_cast<uint32_t>(kind1DValue));
    CAIMain::SendKindValue(p, keyObjectId, 0x20, static_cast<uint32_t>(kind20Value));
    return 0;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */


uint32_t CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_Tick(CAIAgentDarkTribeRecruitment *self, uint32_t unusedArg1, uint32_t unusedArg2)
{
    return self->CAIAgentDarkTribeRecruitment::Tick(unusedArg1, unusedArg2);
}

int32_t CC_CDECL S4R_CAIAgentDarkTribeRecruitment_Scale(int32_t sum, int32_t factorA, int32_t offsetA, int32_t factorB, int32_t offsetB, int32_t cap)
{
    return CAIAgentDarkTribeRecruitment::Scale(sum, factorA, offsetA, factorB, offsetB, cap);
}

/* hook entry points (thin thunks; the members are called qualified) */
void CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DtorBody(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self)
{
    self->game::ai::darktribe::CAIAgentDarkTribeRecruitment::~CAIAgentDarkTribeRecruitment();
    S4R_NO_TAIL_JUMP();
}
game::ai::darktribe::CAIAgentDarkTribeRecruitment *CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self, uint32_t flags)
{
    self->game::ai::darktribe::CAIAgentDarkTribeRecruitment::~CAIAgentDarkTribeRecruitment();
    if (flags & 1)
        game_delete(self);
    return self;
}
