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
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/objects/ObjectBase.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "game/ai/AIConstants.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopterHalls.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/CGameClock.hpp"

using game::simulation::ObjectFlags;

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeManakopterHalls;

namespace game::ai::darktribe {

/* the tags of the halls part, after the base's part (the original's values) */
#define AI_DT_HALLS_TAG_BEGIN  0xA59F1003u   /* before the version (1) */
#define AI_DT_HALLS_TAG_VALUE  0xA59F1005u   /* before the one dword */
#define AI_DT_HALLS_TAG_END    0xA59F1004u   /* the end of the part */

#define AI_DT_HALLS_KIND        0x50                          /* the building kind the lookup asks for */
#define AI_DT_HALLS_TIME_DIVISOR 14u                          /* the time quotient: (+0x20) / 14 */

/* 0x511510 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
CAIAgentDarkTribeManakopterHalls::~CAIAgentDarkTribeManakopterHalls()
{
}

/* 0x5114F0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */

/* 0x505250 (slot 1, ret 8, thiscall; arg1 is the game time T, arg2 is not read). Returns 0, or 7 * P+0x50 << 13 when a hall
   was counted (see the header of this file). A zero time returns 0 at once. */
uint32_t CAIAgentDarkTribeManakopterHalls::Tick(uint32_t time, uint32_t budget)
{
    (void)budget;
    if (time == 0)
        return 0;
    game::ai::sectors::CAIDarkTribeSectorAI *owner = this->owner;
    uint32_t p = owner->PlayerIndex();
    void *building = game::buildings::CBuildingLists::Instance().CurrentObject(static_cast<int>(p), static_cast<int>(AI_DT_HALLS_KIND));
    if (building == nullptr)
        return 0;
    if (static_cast<game::simulation::ObjectBase *>(building)->HasNoFlag(ObjectFlags::Bit25))
        return 0;
    if (PlayerBlockTable()[p * 2] != 0)
        return 0;
    uint32_t timeValue = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    uint32_t q = timeValue / AI_DT_HALLS_TIME_DIVISOR;
    const CAIPlayerSettings &record = AIPlayerSettings(p);
    int32_t diff = static_cast<int32_t>(q) - static_cast<int32_t>(this->stamp);
    if (diff <= record.darkTribeManakopterDelay)
        return 0;
    void *role = static_cast<game::simulation::CBuilding *>(building)->role;
    if (!static_cast<game::roles::buildings::CManakopterHallRole *>(role)->CheckBuilding(static_cast<game::simulation::ObjectBase *>(building))) {
        static_cast<game::roles::buildings::CManakopterHallRole *>(role)->FindPlacement(static_cast<game::simulation::ObjectBase *>(building));
        return 0;
    }
    this->stamp = q;
    uint32_t p50 = static_cast<uint32_t>(record.darkTribeManakopterDelay);
    return (p50 * 7u) << 13;
}

/* 0x505320 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original reads the tag 0xA59F1003, the version
   (1, min 1, max 1), the base's part (0x503110), the tag 0xA59F1005, one dword into +0x28 and the tag 0xA59F1004. */
void CAIAgentDarkTribeManakopterHalls::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(AI_DT_HALLS_TAG_BEGIN);
    stream.ReadIndex(1, 1);
    agents::CAIAgent::Load(stream);
    stream.ReadDwordExpect(AI_DT_HALLS_TAG_VALUE);
    stream >> this->stamp;
    stream.ReadDwordExpect(AI_DT_HALLS_TAG_END);
}

/* 0x505370 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F1003, the version 1, the base's
   part (0x503160), the tag 0xA59F1005, the dword of +0x28 and the tag 0xA59F1004. */
void CAIAgentDarkTribeManakopterHalls::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(AI_DT_HALLS_TAG_BEGIN);
    stream << 1;
    agents::CAIAgent::Save(stream);
    stream.WriteTag(AI_DT_HALLS_TAG_VALUE);
    stream << this->stamp;
    stream.WriteTag(AI_DT_HALLS_TAG_END);
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */


uint32_t CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_Tick(CAIAgentDarkTribeManakopterHalls *self, uint32_t time, uint32_t budget)
{
    return self->CAIAgentDarkTribeManakopterHalls::Tick(time, budget);
}

void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Load(CAIAgentDarkTribeManakopterHalls *self, io::stream::CMemStream *stream)
{
    self->CAIAgentDarkTribeManakopterHalls::Load(*stream);
}

void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Save(CAIAgentDarkTribeManakopterHalls *self, io::stream::CMemStream *stream)
{
    self->CAIAgentDarkTribeManakopterHalls::Save(*stream);
}

/* hook entry points (thin thunks; the members are called qualified) */
void CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DtorBody(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self)
{
    self->game::ai::darktribe::CAIAgentDarkTribeManakopterHalls::~CAIAgentDarkTribeManakopterHalls();
    S4R_NO_TAIL_JUMP();
}
game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self, uint32_t flags)
{
    self->game::ai::darktribe::CAIAgentDarkTribeManakopterHalls::~CAIAgentDarkTribeManakopterHalls();
    if (flags & 1)
        game_delete(self);
    return self;
}
