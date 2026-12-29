/* game/ai/CAIAgentDarkTribeManakopterHalls.hpp - CAIAgentDarkTribeManakopterHalls (RTTI name, vtable 0x5F71A8): the manakopter
   halls agent of the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at
   0x51115C), so it is not rebuilt. Its deleting destructor (slot 0, 0x5114F0) and body (0x511510, a jump to the base body) are
   rebuilt. Its tick (slot 1, 0x505250) is rebuilt too. Its own Load (slot 3, 0x505320) and Save (slot 4, 0x505370) are rebuilt:
   they write one dword after the base's part (the tags 0xA59F1003 to 0xA59F1005). Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBEMANAKOPTERHALLS_HPP
#define S4R_CAIAGENTDARKTRIBEMANAKOPTERHALLS_HPP

#include "game/simulation/FlyingEntityBuckets.hpp"
#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeManakopterHalls final : public agents::CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentDarkTribeManakopterHalls(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentDarkTribeManakopterHalls() override;
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t        stamp{};         /* +0x28: the game's time stamp of the last hall count (0x505250 writes it when it counts a hall; saved by Save) */

    /* the per-player table at 0x732C10 (stride 8): the dword of player p at [p * 2] must be zero for the halls to be counted */
    static const uint32_t *PlayerBlockTable() { return &game::simulation::FlyingEntityBuckets::Instance().counts[1]; }

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    uint32_t Tick(uint32_t time, uint32_t budget) override;  /* 0x505250 (slot 1, ret 8) */
    void Load(io::stream::CMemStream &stream) override;  /* 0x505320 (slot 3, ret 8) */
    void Save(io::stream::CMemStream &stream) override;  /* 0x505370 (slot 4, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls, owner) == 0x24, "CAIAgentDarkTribeManakopterHalls layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls, stamp) == 0x28, "CAIAgentDarkTribeManakopterHalls layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeManakopterHalls.cpp) */
game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self, uint32_t flags); /* 0x5114F0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_DtorBody(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self);                  /* 0x511510 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeManakopterHalls_Tick(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self, uint32_t time, uint32_t budget); /* 0x505250 (slot 1, ret 8) */
void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Load(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self, io::stream::CMemStream *stream);       /* 0x505320 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentDarkTribeManakopterHalls_Save(game::ai::darktribe::CAIAgentDarkTribeManakopterHalls *self, io::stream::CMemStream *stream);       /* 0x505370 (slot 4, ret 8) */

#endif
