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
#include "s4.h"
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
void CAIAgentDarkTribeRecruitment::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}

/* 0x511420 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeRecruitment *CAIAgentDarkTribeRecruitment::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* clamp of the original's range checks (signed): the value is kept between lo and hi */
static int32_t RecruitClamp(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

/* 0x5048E0 (cdecl, six arguments, ret 0): the scale of the recruitment. A and B are ((x * a1) >> 8) + y, where x = a2 (for A)
   or a4 (for B) is clamped to +-0x1000 and y = a3 (for A) or a5 (for B) to +-0x400; C is a6 clamped to 0..0x400; the result
   is min(min(A, B), C). */
int32_t CAIAgentDarkTribeRecruitment::Scale(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6)
{
    int32_t x = RecruitClamp(a2, -0x1000, 0x1000);
    int32_t y = RecruitClamp(a3, -0x400, 0x400);
    int32_t A = ((x * a1) >> 8) + y;
    int32_t x2 = RecruitClamp(a4, -0x1000, 0x1000);
    int32_t y2 = RecruitClamp(a5, -0x400, 0x400);
    int32_t B = ((x2 * a1) >> 8) + y2;
    int32_t C = RecruitClamp(a6, 0, 0x400);
    int32_t m = A < B ? A : B;
    return m < C ? m : C;
}

/* the game's values of the recruitment (the addresses are named by their use; the kinds' pairs are the scale's arguments) */
#define AI_RECRUIT_A_LIMIT      GAME_VAR(int32_t, 0x007D2880)   /* the scale's a2 for kind A */
#define AI_RECRUIT_A_Y          GAME_VAR(int32_t, 0x007D2840)   /* a3 */
#define AI_RECRUIT_A_X2         GAME_VAR(int32_t, 0x007D28A0)   /* a4 */
#define AI_RECRUIT_A_Y2         GAME_VAR(int32_t, 0x007D2850)   /* a5 */
#define AI_RECRUIT_A_CAP        GAME_VAR(int32_t, 0x007D28D0)   /* a6 */
#define AI_RECRUIT_B_LIMIT      GAME_VAR(int32_t, 0x007D2890)   /* the scale's a2 for kind B */
#define AI_RECRUIT_B_Y          GAME_VAR(int32_t, 0x007D2860)   /* a3 */
#define AI_RECRUIT_B_X2         GAME_VAR(int32_t, 0x007D28C0)   /* a4 */
#define AI_RECRUIT_B_Y2         GAME_VAR(int32_t, 0x007D2870)   /* a5 */
#define AI_RECRUIT_B_CAP        GAME_VAR(int32_t, 0x007D28E0)   /* a6 */
#define AI_RECRUIT_FLOOR        GAME_VAR(int32_t, 0x007D28F0)   /* the floor of the sum, clamped to 0..0x3E8 */
#define AI_RECRUIT_TIME_FACTOR  GAME_VAR(int32_t, 0x007D28B0)   /* the factor W of the time term, clamped to 0..0x1000 */
#define AI_RECRUIT_PLAYER_MIN   0x14                            /* the tick needs 20 units (0x509690) */
#define AI_RECRUIT_COUNT_MIN    0x32                            /* the tail adds to the values from 50 units */

/* 0x504640 (slot 1, ret 8, thiscall). Returns 1 when the player has fewer than 20 units (the tick does nothing), else 0.
   The arguments are not read. The sum S = c20 + c1d; the recruitment counts Ra and Rb are the scale minus c34 and c36 (clamped
   to 0..5) when the flag bit 28 (resp. 29) of the player's slot is clear and S is at least the floor. The time term: Q =
   (W * c1d + 0x80) >> 8 against c20 gives the values u (kind 0x20) and v (kind 0x1D). Then 0x509730 sets the kind 0x34 (Ra) and
   0x36 (Rb); when S is below the record's P+0x14, the tail adds 4 to v and (W * 4 + 0x80) >> 8 to u (from 50 units) and sets
   the kinds 0x1D (v) and 0x20 (u). */
uint32_t CAIAgentDarkTribeRecruitment::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    game::ai::sectors::CAIDarkTribeSectorAI *owner = this->owner;
    uint32_t p = owner->PlayerIndex();
    uint32_t count = static_cast<uint32_t>(S4R_CAIMain_PlayerStatValueA(static_cast<int32_t>(p)));
    if (count < AI_RECRUIT_PLAYER_MIN)
        return 1;
    uint32_t flags = AIPlayerSlotFlags(p);
    uint8_t *record = AIPlayerRecord(p);
    uint32_t c1d = S4R_CAIMain_PlayerKindCount(p, 0x1D);
    uint32_t c20 = S4R_CAIMain_PlayerKindCount(p, 0x20);
    uint32_t c34 = S4R_CAIMain_PlayerKindCount(p, 0x34);
    uint32_t c36 = S4R_CAIMain_PlayerKindCount(p, 0x36);
    S4R_CAIMain_PlayerKindCount(p, 0x37);            /* the original's call, its result is not used */
    S4R_CBuildingLists_CountFor(p, 0x31, 2);         /* the original's call, its result is not used */
    int32_t S = static_cast<int32_t>(c20 + c1d);

    int32_t Ra = 0;
    int32_t Rb = 0;
    if (S >= RecruitClamp(AI_RECRUIT_FLOOR, 0, 0x3E8)) {
        if (!(flags & (1u << 28))) {
            int32_t r = Scale(S, AI_RECRUIT_A_LIMIT, AI_RECRUIT_A_Y, AI_RECRUIT_A_X2,
                         AI_RECRUIT_A_Y2, AI_RECRUIT_A_CAP);
            Ra = RecruitClamp(r - static_cast<int32_t>(c34), 0, 5);
        }
        if (!(flags & (1u << 29))) {
            int32_t r = Scale(S, AI_RECRUIT_B_LIMIT, AI_RECRUIT_B_Y, AI_RECRUIT_B_X2,
                         AI_RECRUIT_B_Y2, AI_RECRUIT_B_CAP);
            Rb = RecruitClamp(r - static_cast<int32_t>(c36), 0, 5);
        }
    }

    int32_t W = RecruitClamp(AI_RECRUIT_TIME_FACTOR, 0, 0x1000);
    int32_t u = 0;   /* the value of kind 0x20 */
    int32_t v = 0;   /* the value of kind 0x1D */
    int32_t Q = (W * static_cast<int32_t>(c1d) + 0x80) >> 8;
    if (Q < static_cast<int32_t>(c20)) {
        if (W > 0) {
            int32_t w = static_cast<int32_t>(static_cast<int32_t>(c20 << 8) / W) - static_cast<int32_t>(c1d);
            if (w >= 0)
                v = w > 10 ? 10 : w;
        }
    } else {
        int32_t t = Q - static_cast<int32_t>(c20);
        u = t < 0 ? 0 : (t > 10 ? 10 : t);
    }

    uint32_t X = owner->key0F4;
    S4R_CAIMain_SendKindValue(p, X, 0x34, static_cast<uint32_t>(Ra));
    S4R_CAIMain_SendKindValue(p, X, 0x36, static_cast<uint32_t>(Rb));

    /* the record's P+0x14 bounds the tail (signed compare, the original's jge) */
    int32_t bound = *reinterpret_cast<int32_t *>(record + 0x14);
    if (S >= bound)
        return 0;
    if (static_cast<int32_t>(count) >= static_cast<int32_t>(AI_RECRUIT_COUNT_MIN)) {
        v += 4;
        u += (W * 4 + 0x80) >> 8;
    }
    S4R_CAIMain_SendKindValue(p, X, 0x1D, static_cast<uint32_t>(v));
    S4R_CAIMain_SendKindValue(p, X, 0x20, static_cast<uint32_t>(u));
    return 0;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
void CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DtorBody(CAIAgentDarkTribeRecruitment *self)
{
    self->DtorBody();
}

CAIAgentDarkTribeRecruitment *CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DeletingDtor(CAIAgentDarkTribeRecruitment *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_Tick(CAIAgentDarkTribeRecruitment *self, uint32_t arg1, uint32_t arg2)
{
    return self->Tick(arg1, arg2);
}

int32_t CC_CDECL S4R_CAIAgentDarkTribeRecruitment_Scale(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6)
{
    return CAIAgentDarkTribeRecruitment::Scale(a1, a2, a3, a4, a5, a6);
}
