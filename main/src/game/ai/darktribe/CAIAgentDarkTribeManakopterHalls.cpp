/**
 * @file CAIAgentDarkTribeManakopterHalls.cpp
 * @brief CAIAgentDarkTribeManakopterHalls
 * @details
 *   `src/game/ai/CAIAgentDarkTribeManakopterHalls.cpp` (with `CAIAgentDarkTribeManakopterHalls.hpp`)
 *   the Dark Tribe's manakopter halls agent (vtable 0x5F71A8). Constructor inline in 0x511040 (store at 0x51115C). Rebuilt: the deleting destructor (0x5114F0), the body (0x511510), the tick (slot 1, 0x505250: the halls lookup 0x426040 on the table 0x6E4F80 (kind 0x50), the time quotient of 0xA32A04+0x20 divided by 14 against the stamp at +0x28, the role checks 0x431B90 and 0x431C00; returns 7 * P+0x50 << 13 on success), Load (slot 3, 0x505320: tags 0xA59F1003 to 0xA59F1005, one dword at +0x28) and Save (slot 4, 0x505370). The field at +0x28 is named `stamp`. Checked: build, checkrets, the seed check (84 of 84), in game: Romans 1 (1269 of 1269), Dark Tribe mission 2 (`dark02.map`): the tick runs (hit log); no return path was reached in 25 s (not run).
 */

/*
 * CAIAgentDarkTribeManakopterHalls.cpp - CAIAgentDarkTribeManakopterHalls (CAIAgentDarkTribeManakopterHalls.hpp), the
 * manakopter halls agent of the Dark Tribe's AI (vtable 0x5F71A8). Rebuilt: the deleting destructor (0x5114F0), the body
 * (0x511510), the tick (slot 1, 0x505250), Load (slot 3, 0x505320) and Save (slot 4, 0x505370). The constructor is inline in
 * 0x511040 (original).
 *
 * The tick (0x505250, ret 8, thiscall; arg1 is the game time T) draws nothing. It counts the halls of the player with 0x426040
 * (the original's building lookup at the table 0x6E4F80, kind 0x50); the building's flag 0x2000000 and the table entry of the
 * player at 0x732C10 + p * 8 must be clear; the time quotient q = (the game time object's +0x20) / 14 must be above the stamp
 * (+0x28) by more than the record's P+0x50; then the building's role (+0x58) is checked (0x431B90; when it fails, 0x431C00 runs
 * and the tick returns 0). On success the stamp is q and the tick returns 7 * P+0x50 << 13.
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopterHalls.hpp"
#include "game/CBuildingLists.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeManakopterHalls;
using game::ai::stream::StreamReadDword;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

namespace game::ai::darktribe {

/* the tags of the halls part, after the base's part (the original's values) */
#define AI_DT_HALLS_TAG_BEGIN  0xA59F1003u   /* before the version (1) */
#define AI_DT_HALLS_TAG_VALUE  0xA59F1005u   /* before the one dword */
#define AI_DT_HALLS_TAG_END    0xA59F1004u   /* the end of the part */

#define AI_DT_HALLS_KIND        0x50                          /* the building kind the lookup asks for */
#define AI_DT_HALLS_FLAG        0x2000000                     /* the building's flag at +0x14 (must be set) */
#define AI_DT_HALLS_PLAYER_TABLE ((const uint32_t *)0x00732C10) /* per player (stride 8): the dword at p * 8 (must be zero) */
#define AI_DT_HALLS_TIME_OBJECT  GAME_VAR(uint8_t *, 0x00A32A04) /* the game time object: its dword at +0x20 */
#define AI_DT_HALLS_TIME_DIVISOR 14u                          /* the time quotient: (+0x20) / 14 */

/* 0x511510 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CAIAgentDarkTribeManakopterHalls::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}

/* 0x5114F0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeManakopterHalls *CAIAgentDarkTribeManakopterHalls::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x505250 (slot 1, ret 8, thiscall; arg1 is the game time T, arg2 is not read). Returns 0, or 7 * P+0x50 << 13 when a hall
   was counted (see the header of this file). A zero time returns 0 at once. */
uint32_t CAIAgentDarkTribeManakopterHalls::Tick(uint32_t time, uint32_t arg2)
{
    (void)arg2;
    if (time == 0)
        return 0;
    void *owner = this->owner;
    uint32_t p = AIOwnerPlayerIndex(owner);
    void *building = FUN_00426040_Find(&game::simulation::CBuildingLists::Instance(), p, AI_DT_HALLS_KIND);
    if (building == nullptr)
        return 0;
    if (!(*reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(building) + 0x14) & AI_DT_HALLS_FLAG))
        return 0;
    if (AI_DT_HALLS_PLAYER_TABLE[p * 2] != 0)
        return 0;
    uint32_t timeValue = *reinterpret_cast<uint32_t *>(AI_DT_HALLS_TIME_OBJECT + 0x20);
    uint32_t q = timeValue / AI_DT_HALLS_TIME_DIVISOR;
    uint8_t *record = AIPlayerRecord(p);
    int32_t diff = static_cast<int32_t>(q) - static_cast<int32_t>(this->stamp);
    if (diff <= *reinterpret_cast<int32_t *>(record + 0x50))
        return 0;
    void *role = *reinterpret_cast<void **>(static_cast<uint8_t *>(building) + 0x58);
    if (!FUN_00431B90_Check(role, building)) {
        FUN_00431C00_Other(role, building);
        return 0;
    }
    this->stamp = q;
    uint32_t p50 = *reinterpret_cast<uint32_t *>(record + 0x50);
    return (p50 * 7u) << 13;
}

/* 0x505320 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original reads the tag 0xA59F1003, the version
   (1, min 1, max 1), the base's part (0x503110), the tag 0xA59F1005, one dword into +0x28 and the tag 0xA59F1004. */
void CAIAgentDarkTribeManakopterHalls::Load(void *stream)
{
    StreamReadDwordExpect(stream, AI_DT_HALLS_TAG_BEGIN);
    StreamReadIndex(stream, 1, 1);
    S4R_CAIAgent_Load(this, stream);
    StreamReadDwordExpect(stream, AI_DT_HALLS_TAG_VALUE);
    this->stamp = StreamReadDword(stream);
    StreamReadDwordExpect(stream, AI_DT_HALLS_TAG_END);
}

/* 0x505370 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F1003, the version 1, the base's
   part (0x503160), the tag 0xA59F1005, the dword of +0x28 and the tag 0xA59F1004. */
void CAIAgentDarkTribeManakopterHalls::Save(void *stream)
{
    StreamWriteTag(stream, AI_DT_HALLS_TAG_BEGIN);
    StreamWriteDword(stream, 1);
    S4R_CAIAgent_Save(this, stream);
    StreamWriteTag(stream, AI_DT_HALLS_TAG_VALUE);
    StreamWriteDword(stream, this->stamp);
    StreamWriteTag(stream, AI_DT_HALLS_TAG_END);
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
void CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DtorBody(CAIAgentDarkTribeManakopterHalls *self)
{
    self->DtorBody();
}

CAIAgentDarkTribeManakopterHalls *CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DeletingDtor(CAIAgentDarkTribeManakopterHalls *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

uint32_t CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_Tick(CAIAgentDarkTribeManakopterHalls *self, uint32_t time, uint32_t arg2)
{
    return self->Tick(time, arg2);
}

void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Load(CAIAgentDarkTribeManakopterHalls *self, void *stream)
{
    self->Load(stream);
}

void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Save(CAIAgentDarkTribeManakopterHalls *self, void *stream)
{
    self->Save(stream);
}
