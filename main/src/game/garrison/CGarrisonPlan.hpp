/* game/garrison/CGarrisonPlan.hpp - CGarrisonPlan (a guess, no RTTI: the 20-byte record of a garrison building's second list):
   five dwords, copied as a whole. The list is msvc6::Vector<CGarrisonPlan>, in the building object at +0xC0: first at
   +0xC4, last at +0xC8, end at +0xCC. The copy 0x4635C0 (CopyDown) is the list's clear when called with first and last. */
#ifndef S4R_GARRISONPLAN_HPP
#define S4R_GARRISONPLAN_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace game::garrison {

struct CGarrisonPlan {
    uint32_t targetCount;      /* +0x00: the count the plan aims for (DepositGarrisonPlans places it, ServeGarrisonPlans delivers up to it) */
    uint32_t goodsKind;        /* +0x04: the goods kind (DepositNear, DeliverNearest and the plan lookups by kind) */
    uint32_t requestedCount;   /* +0x08: added by AddGarrisonPlanRequest; a plan with it set has work */
    uint32_t deliveredCount;   /* +0x0C: credited by CreditGarrisonPlan, taken back by TakeGarrisonPlanAmount */
    uint32_t lastDeliveryTick; /* +0x10: the game tick of the last delivery (ServeGarrisonPlans) */

    /* 0x463630 (cdecl, two arguments: the destination, the source; ret 0): the element copy of the plan list; copies all
       five dwords. A null destination does nothing. Static: it does not use this. */
    static void CopyElement(CGarrisonPlan *dest, const CGarrisonPlan *src);
};

static_assert(sizeof(CGarrisonPlan) == 0x14, "a garrison plan is 0x14 bytes");

typedef msvc6::Vector<CGarrisonPlan> CGarrisonPlanList;

}

/* the hook entries: CopyDown for 0x4635C0 (thiscall: the list in ecx; dest and src as stack arguments; ret 8) and the
   insert for 0x4632F0 (thiscall: the list in ecx; the position, the count and the value as stack arguments; ret 0xC) */
game::garrison::CGarrisonPlan *CC_THISCALL S4R_CGarrisonPlanList_CopyDown(game::garrison::CGarrisonPlanList *self,
                                                                          game::garrison::CGarrisonPlan *dest,
                                                                          const game::garrison::CGarrisonPlan *src);
void CC_THISCALL S4R_CGarrisonPlanList_InsertN(game::garrison::CGarrisonPlanList *self, game::garrison::CGarrisonPlan *pos,
                                               unsigned count, const game::garrison::CGarrisonPlan *value);
/* 0x463630 (cdecl, ret 0): thunk to CGarrisonPlan::CopyElement */
void CC_CDECL S4R_CGarrisonPlan_CopyElement(game::garrison::CGarrisonPlan *dest, const game::garrison::CGarrisonPlan *src);

#endif
