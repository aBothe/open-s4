/* game/ai/CAIAgentGlobalSuicideMission.hpp - CAIAgentGlobalSuicideMission (RTTI name, vtable 0x5F6940): the global suicide
   mission agent of a player's AI. It is a sub-object of the owner (a players::CAIPlayerAI, at its +0x214, built
   inline by the owner's constructor at 0x50CA5D, original, with the name "global suicide"), so its size is not asserted.
   Its owner (+0x24) is that CAIPlayerAI, not a sector AI as for the other agents. Its tick (slot 1, 0x506A00, rebuilt) reads the owner's target record at
   +0x23C (a CAITaskForce) and calls its slot 8; the nested search FindTarget
   (0x506930) is rebuilt too. Its Load (slot 3) and Save (slot 4) write only the base's part and the tags (no fields of its
   own). Namespace game::ai. */
#ifndef S4R_CAIAGENTGLOBALSUICIDEMISSION_HPP
#define S4R_CAIAGENTGLOBALSUICIDEMISSION_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::players {
class CAIPlayerAI;
}

namespace game::ai::agents {
class CAIAgentGlobalSuicideMission final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentGlobalSuicideMission(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentGlobalSuicideMission() override;
    players::CAIPlayerAI *owner;           /* +0x24: the player's AI, set by 0x506920 from the owner's constructor (0x50CA8D) */

    /* the functions; the hook thunks S4R_CAIAgentGlobalSuicideMission_* below call these */
    void Load(io::stream::CMemStream &stream) override;  /* 0x506BE0 (slot 3, ret 8) */
    void Save(io::stream::CMemStream &stream) override;  /* 0x506C20 (slot 4, ret 8) */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x506A00 (slot 1, ret 8) */
    /* 0x506920 (thiscall, one argument; ret 4): sets the owner (+0x24). The owner's constructor (0x50CA8D) calls it. */
    void SetOwner(players::CAIPlayerAI *newOwner);
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentGlobalSuicideMission, owner) == 0x24, "CAIAgentGlobalSuicideMission layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentGlobalSuicideMission.cpp; thiscall unless noted) */
game::ai::agents::CAIAgentGlobalSuicideMission *CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DeletingDtor(game::ai::agents::CAIAgentGlobalSuicideMission *self, uint32_t flags); /* 0x50CAC0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DtorBody(game::ai::agents::CAIAgentGlobalSuicideMission *self);                                                /* 0x50CAE0 (ret 0) */
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Load(game::ai::agents::CAIAgentGlobalSuicideMission *self, io::stream::CMemStream *stream);                                       /* 0x506BE0 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Save(game::ai::agents::CAIAgentGlobalSuicideMission *self, io::stream::CMemStream *stream);                                       /* 0x506C20 (slot 4, ret 8) */
uint32_t CC_THISCALL S4R_CAIAgentGlobalSuicideMission_Tick(game::ai::agents::CAIAgentGlobalSuicideMission *self, uint32_t now, uint32_t budget); /* 0x506A00 (slot 1, ret 8) */
void CC_THISCALL S4R_CAIAgentGlobalSuicideMission_SetOwner(game::ai::agents::CAIAgentGlobalSuicideMission *self, game::ai::players::CAIPlayerAI *owner); /* 0x506920 (ret 4) */
uint32_t CC_CDECL S4R_CAIAgentGlobalSuicideMission_FindTarget(uint32_t flag, uint32_t kind, int32_t x, int32_t y);                  /* 0x506930 (cdecl, ret 0) */

#endif
