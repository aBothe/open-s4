/* game/ai/taskforce/CAITaskForceSquad.hpp - CAITaskForceSquad (vtable 0x5F7810): a task force of squad members, derived from
   CAITaskForce. Its own fields are four counters of the members by kind, at +0x60 (kind 2) to +0x6C (kind 5); the
   kind of a member is the nibble at +0x14 of its object (0x5084C0). The counters are raised by the member add (not
   rebuilt yet) and lowered when a member leaves (slot 6).
   Rebuilt here (disassembly): slot 4 (0x5164E0, KindCount), slot 6 (0x5165B0, RemoveMember) and slot 7 (0x516630,
   ClearMembers). Not rebuilt: slot 5 (0x516530, it calls the base slot 5 at 0x5147B0), slot 8 (0x516650), slot 10
   (0x5167F0) and the vtable's other slots (which are the base's).
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCESQUAD_HPP
#define S4R_CAITASKFORCESQUAD_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceSquad  ((const void *)0x005F7810)

/* the kinds that the counters hold: kind 2 is the first counter, kind 5 the last */
#define AI_TF_SQUAD_KIND_FIRST  2
#define AI_TF_SQUAD_KIND_COUNT  4

class CAITaskForceSquad : public CAITaskForce {
public:
    /* the base is 0x4C bytes long (its last field, stateStamp, ends there); the counters start at +0x60 */
    uint8_t unknown4C[0x14];         /* +0x4C: not known (the rest of the base) */
    int32_t kindCount[AI_TF_SQUAD_KIND_COUNT]; /* +0x60..+0x6C: the members by kind 2..5 */

    /* 0x5164E0 (thiscall, one argument (the kind), ret 4): the counter of the kind, -1 when the kind is outside 2..5 */
    int32_t KindCount(int32_t kind);
    /* 0x5165B0 (thiscall, one argument (the member), ret 4): removes the member (CAITaskForce::RemoveChild); when it is
       done, the counter of the member's kind goes down; returns the RemoveChild result */
    uint32_t RemoveMember(uint8_t *member);
    /* 0x516630 (thiscall, ret 0): clears the members (CAITaskForce::ClearChildren) and the four counters */
    void ClearMembers();
};

static_assert(offsetof(CAITaskForceSquad, kindCount) == 0x60, "CAITaskForceSquad::kindCount");
static_assert(sizeof(CAITaskForceSquad) == 0x70, "CAITaskForceSquad size");

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceSquad.cpp) */
int32_t CC_THISCALL S4R_CAITaskForceSquad_KindCount(game::ai::taskforce::CAITaskForceSquad *self, int32_t kind);   /* 0x5164E0 (ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForceSquad_RemoveMember(game::ai::taskforce::CAITaskForceSquad *self, uint8_t *member); /* 0x5165B0 (ret 4) */
void CC_THISCALL S4R_CAITaskForceSquad_ClearMembers(game::ai::taskforce::CAITaskForceSquad *self);                   /* 0x516630 (ret 0) */

#endif
