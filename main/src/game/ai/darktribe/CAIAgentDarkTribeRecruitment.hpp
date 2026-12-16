/* game/ai/CAIAgentDarkTribeRecruitment.hpp - CAIAgentDarkTribeRecruitment (RTTI name, vtable 0x5F7208): the recruitment agent of
   the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x5110D9), so
   it is not rebuilt. Its deleting destructor (slot 0, 0x511420) and body (0x511440, a jump to the base body) are rebuilt. Its
   tick (slot 1, 0x504640) and the scale helper 0x5048E0 (cdecl) are rebuilt too. Load and Save (slots 3 and 4) are the base's.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBERECRUITMENT_HPP
#define S4R_CAIAGENTDARKTRIBERECRUITMENT_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeRecruitment : public agents::CAIAgent {
public:
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    void DtorBody();  /* 0x511440 (ret 0) */
    CAIAgentDarkTribeRecruitment *DeletingDtor(uint32_t flags);  /* 0x511420 (slot 0, ret 4) */
    uint32_t Tick(uint32_t arg1, uint32_t arg2);  /* 0x504640 (slot 1, ret 8) */
    /* 0x5048E0 (cdecl, six arguments, ret 0): the scale of the recruitment (no use of the object) */
    static int32_t Scale(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6);
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeRecruitment, owner) == 0x24, "CAIAgentDarkTribeRecruitment layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeRecruitment.cpp) */
game::ai::darktribe::CAIAgentDarkTribeRecruitment *CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self, uint32_t flags); /* 0x511420 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DtorBody(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self);                  /* 0x511440 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_Tick(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self, uint32_t arg1, uint32_t arg2); /* 0x504640 (slot 1, ret 8) */
int32_t CC_CDECL S4R_CAIAgentDarkTribeRecruitment_Scale(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6); /* 0x5048E0 (ret 0) */

#endif
