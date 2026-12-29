/* game/ai/CAIAgentDarkTribeSquadManager.hpp - CAIAgentDarkTribeSquadManager (RTTI name, vtable 0x5F71C0): the squad manager agent
   of the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x51113C), so
   it is not rebuilt. Its deleting destructor (slot 0, 0x5114C0) and body (0x5114E0, a jump to the base body) are rebuilt. Its
   tick (slot 1, 0x504B80) and its helpers (AttachMembers 0x5049A0, LinkNodes 0x504A80, MarkObjects 0x504B00) are rebuilt too.
   Load and Save (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBESQUADMANAGER_HPP
#define S4R_CAIAGENTDARKTRIBESQUADMANAGER_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeSquadManager final : public agents::CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentDarkTribeSquadManager(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentDarkTribeSquadManager() override;
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t        phase{};         /* +0x28: 0 to 7; the tick switches on it (1, 3, 5, 6) and adds one each tick (and 0x7) */

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    void AttachMembers(uint32_t slot, uint32_t typeArg, uint32_t limit);  /* 0x5049A0 (ret 0xC) */
    void LinkNodes(uint32_t slot);  /* 0x504A80 (ret 4) */
    void MarkObjects(uint32_t kind, uint32_t slot);  /* 0x504B00 (ret 8) */
    uint32_t Tick(uint32_t time, uint32_t budget) override;  /* 0x504B80 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeSquadManager, owner) == 0x24, "CAIAgentDarkTribeSquadManager layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeSquadManager, phase) == 0x28, "CAIAgentDarkTribeSquadManager layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeSquadManager.cpp; thiscall unless noted) */
game::ai::darktribe::CAIAgentDarkTribeSquadManager *CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeSquadManager *self, uint32_t flags); /* 0x5114C0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_DtorBody(game::ai::darktribe::CAIAgentDarkTribeSquadManager *self);                                              /* 0x5114E0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_Tick(game::ai::darktribe::CAIAgentDarkTribeSquadManager *self, uint32_t time, uint32_t budget); /* 0x504B80 (slot 1, ret 8) */
void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_AttachMembers(game::ai::darktribe::CAIAgentDarkTribeSquadManager *self, uint32_t slot, uint32_t typeArg, uint32_t limit); /* 0x5049A0 (ret 0xC) */
void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_LinkNodes(game::ai::darktribe::CAIAgentDarkTribeSquadManager *self, uint32_t slot); /* 0x504A80 (ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_MarkObjects(game::ai::darktribe::CAIAgentDarkTribeSquadManager *self, uint32_t kind, uint32_t slot); /* 0x504B00 (ret 8) */

#endif
