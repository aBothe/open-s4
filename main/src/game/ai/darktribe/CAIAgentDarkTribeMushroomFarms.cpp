/**
 * @file CAIAgentDarkTribeMushroomFarms.cpp
 * @brief CAIAgentDarkTribeMushroomFarms
 * @details
 *   `src/game/ai/CAIAgentDarkTribeMushroomFarms.cpp` (with `CAIAgentDarkTribeMushroomFarms.hpp`)
 *   the Dark Tribe's mushroom farms agent (vtable 0x5F7220). Constructor inline in 0x511040 (store at 0x5110B9). Rebuilt: the deleting destructor (0x5113F0), the body (0x511410) and the tick (slot 1, 0x505130: the time setting 0x7D8960 clamped to 1..3600, one draw on success, returns (draw + 14 G) << 12; 0x3E8000 when the kind-0x31 count is not above zero). Kept as calls: 0x5082F0, 0x508AD0 and the kind tests of the owner's object at +0x414 (slots 4 and 5, stdcall). Load and Save are the base's. Checked: build, checkrets, the seed check (84 of 84), in game: Romans 1 (1269 of 1269), Dark Tribe mission 2 (`dark02.map`): the tick runs (hit log); no return path was reached in 25 s (not run).
 */

/*
 * CAIAgentDarkTribeMushroomFarms.cpp - CAIAgentDarkTribeMushroomFarms (CAIAgentDarkTribeMushroomFarms.hpp), the mushroom farms
 * agent of the Dark Tribe's AI (vtable 0x5F7220). Rebuilt: the deleting destructor (0x5113F0), the body (0x511410) and the tick
 * (slot 1, 0x505130). The constructor is inline in 0x511040 (original), so it is not rebuilt.
 *
 * The tick (0x505130, ret 8, thiscall; arg1 is the game time T, arg2 is not read) returns a time: 0 when T is zero, when the
 * owner's value (+0xF4) is not valid (0x5082F0), or when the player's pending count is not positive. The count of kind 0x31
 * (0x508AD0 with 2) is used here, unlike the recruitment. The player's record P gives the limit: with P+0x34 above zero the
 * limit is P+0x30 + (P+0x34 * T) / 50400 (unsigned), and a count not below a non-zero limit returns 0. Then the owner's object
 * (+0x414) must accept kind 0x31 (slot 4, then slot 5). The result is (draw + 14 * G) << 12, where G is the time setting
 * 0x7D8960 clamped to 1..3600 and the draw is the generator's bits 16..22 (one draw). The early exit returns 0x3E8000 when the
 * count is not above zero.
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeMushroomFarms.hpp"
#include "game/CBuildingLists.hpp"
#include "game/ai/AIObjectTable.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeMushroomFarms;

namespace game::ai::darktribe {

#define AI_DT_MUSHROOM_OWNER_VALUE  0xF4        /* owner+0xF4: the value the validity test reads (0x5082F0) */
#define AI_DT_MUSHROOM_OBJECT       0x414       /* owner+0x414: the object with the kind tests (stdcall virtuals, slots 4 and 5) */
#define AI_DT_MUSHROOM_KIND         0x31        /* the kind of the count and of the object tests */
#define AI_DT_MUSHROOM_DIVISOR      50400u      /* the record's time quotient: (P+0x34 * T) / 50400 */
#define AI_DT_MUSHROOM_EMPTY_RESULT 0x3E8000    /* the result when the count is not above zero (1000 << 12) */
#define AI_DT_MUSHROOM_TIME_SETTING GAME_VAR(int32_t, 0x007D8960)   /* the time setting G, clamped to 1..0xE10 */
#define AI_DT_MUSHROOM_DRAW_MASK    0x7F        /* the draw: bits 16 to 22 of the seed */

/* 0x511410 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CAIAgentDarkTribeMushroomFarms::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}

/* 0x5113F0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeMushroomFarms *CAIAgentDarkTribeMushroomFarms::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the object's kind tests (stdcall: the object first, then the kind; slots 4 and 5) */
static uint8_t MushroomTestSlot4(void *obj, uint32_t kind)
{
    return reinterpret_cast<uint8_t (CC_STDCALL *)(void *, uint32_t)>(VFUNC(obj, 4))(obj, kind);
}
static uint8_t MushroomTestSlot5(void *obj, uint32_t kind)
{
    return reinterpret_cast<uint8_t (CC_STDCALL *)(void *, uint32_t)>(VFUNC(obj, 5))(obj, kind);
}

/* 0x505130 (slot 1, ret 8, thiscall; arg1 is the game time T, arg2 is not read). Returns a time (see the header). */
uint32_t CAIAgentDarkTribeMushroomFarms::Tick(uint32_t time, uint32_t arg2)
{
    (void)arg2;
    if (time == 0)
        return 0;
    void *owner = this->owner;
    uint32_t value = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(owner) + AI_DT_MUSHROOM_OWNER_VALUE);
    if (!S4R_AIObjectTable_Flag24Or25(value))
        return 0;
    uint32_t p = AIOwnerPlayerIndex(owner);
    uint32_t count = S4R_CBuildingLists_CountFor(p, AI_DT_MUSHROOM_KIND, 2);
    if (static_cast<int32_t>(count) <= 0)
        return AI_DT_MUSHROOM_EMPTY_RESULT;

    uint8_t *record = AIPlayerRecord(p);
    int32_t p34 = *reinterpret_cast<int32_t *>(record + 0x34);
    if (p34 > 0) {
        uint32_t product = static_cast<uint32_t>(p34) * time;
        uint32_t quotient = product / AI_DT_MUSHROOM_DIVISOR;
        uint32_t limit = *reinterpret_cast<uint32_t *>(record + 0x30) + quotient;
        if (limit != 0 && static_cast<int32_t>(count) >= static_cast<int32_t>(limit))
            return 0;
    }

    void *obj = *reinterpret_cast<void **>(static_cast<uint8_t *>(owner) + AI_DT_MUSHROOM_OBJECT);
    if (!MushroomTestSlot4(obj, AI_DT_MUSHROOM_KIND))
        return 0;
    if (!MushroomTestSlot5(obj, AI_DT_MUSHROOM_KIND))
        return 0;

    int32_t G = AI_DT_MUSHROOM_TIME_SETTING;
    if (G < 1)
        G = 1;
    else if (G > 0xE10)
        G = 0xE10;
    uint32_t draw = AIDrawBits(AI_DT_MUSHROOM_DRAW_MASK);
    return (draw + static_cast<uint32_t>(G) * 14u) << 12;
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
void CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DtorBody(CAIAgentDarkTribeMushroomFarms *self)
{
    self->DtorBody();
}

CAIAgentDarkTribeMushroomFarms *CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DeletingDtor(CAIAgentDarkTribeMushroomFarms *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_Tick(CAIAgentDarkTribeMushroomFarms *self, uint32_t time, uint32_t arg2)
{
    return self->Tick(time, arg2);
}
