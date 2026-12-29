/* game/ai/CAIAgentDarkTribeRecruitment.hpp - CAIAgentDarkTribeRecruitment (RTTI name, vtable 0x5F7208): the recruitment agent of
   the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x5110D9), so
   it is not rebuilt. Its deleting destructor (slot 0, 0x511420) and body (0x511440, a jump to the base body) are rebuilt. Its
   tick (slot 1, 0x504640) and the scale helper 0x5048E0 (cdecl) are rebuilt too. Load and Save (slots 3 and 4) are the base's.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBERECRUITMENT_HPP
#define S4R_CAIAGENTDARKTRIBERECRUITMENT_HPP

#include "game/ai/config/CAIConfigInt.hpp"
#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeRecruitment final : public agents::CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentDarkTribeRecruitment(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentDarkTribeRecruitment() override;
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    uint32_t Tick(uint32_t unusedArg1, uint32_t unusedArg2) override;  /* 0x504640 (slot 1, ret 8) */
    /* 0x5048E0 (cdecl, six arguments, ret 0): the scale of the recruitment (no use of the object) */
    static int32_t Scale(int32_t sum, int32_t factorA, int32_t offsetA, int32_t factorB, int32_t offsetB, int32_t cap);

    /* the globals of the recruitment's two scales (kind A and kind B: factorA/factorB, offsetA/offsetB, cap), the floor
       of their sum (clamped to 0..0x3E8) and the time factor (clamped to 0..0x1000); the addresses are 0x7D28xx */
    static int32_t &KindALimit() { return ::game::ai::config::CAIConfigInt::DTGardenerMax1A256Var().m_value; }   /* the scale's factorA for kind A */
    static int32_t &KindAY() { return ::game::ai::config::CAIConfigInt::DTGardenerMax1BVar().m_value; }       /* offsetA */
    static int32_t &KindAX2() { return ::game::ai::config::CAIConfigInt::DTGardenerMax2A256Var().m_value; }      /* factorB */
    static int32_t &KindAY2() { return ::game::ai::config::CAIConfigInt::DTGardenerMax2BVar().m_value; }      /* offsetB */
    static int32_t &KindACap() { return ::game::ai::config::CAIConfigInt::DTGardenerMaxVar().m_value; }     /* cap */
    static int32_t &KindBLimit() { return ::game::ai::config::CAIConfigInt::DTShamanMax1A256Var().m_value; }   /* the scale's factorA for kind B */
    static int32_t &KindBY() { return ::game::ai::config::CAIConfigInt::DTShamanMax1BVar().m_value; }       /* offsetA */
    static int32_t &KindBX2() { return ::game::ai::config::CAIConfigInt::DTShamanMax2A256Var().m_value; }      /* factorB */
    static int32_t &KindBY2() { return ::game::ai::config::CAIConfigInt::DTShamanMax2BVar().m_value; }      /* offsetB */
    static int32_t &KindBCap() { return ::game::ai::config::CAIConfigInt::DTShamanMaxVar().m_value; }     /* cap */
    static int32_t &SumFloor() { return ::game::ai::config::CAIConfigInt::DTFightersMinVar().m_value; }     /* the floor of the sum, clamped to 0..0x3E8 */
    static int32_t &TimeFactor() { return ::game::ai::config::CAIConfigInt::DTBowmanToSwordsmanRatio256Var().m_value; }   /* the factor W of the time term, clamped to 0..0x1000 */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeRecruitment, owner) == 0x24, "CAIAgentDarkTribeRecruitment layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeRecruitment.cpp) */
game::ai::darktribe::CAIAgentDarkTribeRecruitment *CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self, uint32_t flags); /* 0x511420 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DtorBody(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self);                  /* 0x511440 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_Tick(game::ai::darktribe::CAIAgentDarkTribeRecruitment *self, uint32_t unusedArg1, uint32_t unusedArg2); /* 0x504640 (slot 1, ret 8) */
int32_t CC_CDECL S4R_CAIAgentDarkTribeRecruitment_Scale(int32_t sum, int32_t factorA, int32_t offsetA, int32_t factorB, int32_t offsetB, int32_t cap); /* 0x5048E0 (ret 0) */

#endif
