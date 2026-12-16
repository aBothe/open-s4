/* game/ai/taskforce/CTaskForceWarMachines.hpp - CTaskForceWarMachines (RTTI name; vtable 0x5F7708): the war machine task force.
   It derives from CAITaskForce (base 0x54 bytes). Its own field is the queue of targets at +0x54, the same layout as the
   squad's and CAITaskForceDerived's. Slot 9 (0x5176D0, IsAddEntityOk) reads the member count (childCount at +0x0C) and the
   entity's kind. Slot 2 is the scalar deleting destructor (0x515300, ScalarDtor). Slot 10 (0x517830, RunStates) is the state
   machine by byte35. Namespace game::ai::taskforce. */
#ifndef S4R_CTASKFORCEWARMACHINES_HPP
#define S4R_CTASKFORCEWARMACHINES_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CTaskForceWarMachines ((const void *)0x005F7708)

/* the object kind (the nibble from AIObjectTable) that a war machine task force takes */
#define AI_TF_WAR_MACHINE_KIND     8

/* the member limit of a war machine task force: a new member is accepted while childCount is below this */
#define AI_TF_WAR_MACHINE_LIMIT    1

/* the values of byte35 that RunStates handles (the names are by what each case does) */
#define AI_TF_WM_SUB_RESUME        0x64  /* RunStates returns without a change */
#define AI_TF_WM_SUB_CHECK         0x65  /* the first member's value against 0x40 */
#define AI_TF_WM_SUB_ROUTE         0x66  /* the route, then byte35 = 0x65 */
#define AI_TF_WM_SUB_WAIT          0x67  /* the target queue against the position */

class CTaskForceWarMachines : public CAITaskForce {
public:
    int32_t target[3];               /* +0x54..+0x5C: the queued targets, packed; -1 when empty (the squad's layout) */

    /* 0x5176D0 (vtable slot 9, thiscall, one stack argument (the entity id), ret 4). An entity whose kind is a war machine (8)
       is accepted while childCount is below the limit. A kind other than 8 logs "... is not a war machine!" (0x508FA0) and
       returns false. Kind 8 at the limit logs "... Entity limit reached!" and returns false. */
    bool IsAddEntityOk(uint32_t entity);

    /* 0x515300 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. It runs the
       shared destructor body (the CAITaskForceEx vtable, then the base body 0x514720) and frees the object when flags & 1. */
    CTaskForceWarMachines *ScalarDtor(uint32_t flags);

    /* 0x517830 (vtable slot 10, thiscall, no arguments, ret 0): byte34 = 8, then up to ten steps of the state machine by
       byte35. Each step is one of the AI_TF_WM_SUB_* cases; the others (and the states above 0x67) go to the default, which
       clears byte35 and byte36 and, when the state was not 1, sets the state to 1 and stamps the AI clock. */
    void RunStates();
};

static_assert(offsetof(CTaskForceWarMachines, target) == 0x54, "CTaskForceWarMachines::target");
static_assert(sizeof(CTaskForceWarMachines) == 0x60, "CTaskForceWarMachines size");

} /* namespace game::ai::taskforce */

/* hook entry points (CTaskForceWarMachines.cpp) */
game::ai::taskforce::CTaskForceWarMachines *CC_THISCALL S4R_CTaskForceWarMachines_ScalarDtor_515300(game::ai::taskforce::CTaskForceWarMachines *self, uint32_t flags); /* 0x515300 (thiscall, ret 4) */
bool CC_THISCALL S4R_CTaskForceWarMachines_IsAddEntityOk_5176D0(game::ai::taskforce::CTaskForceWarMachines *self, uint32_t entity); /* 0x5176D0 (thiscall, ret 4) */
void CC_THISCALL S4R_CTaskForceWarMachines_RunStates_517830(game::ai::taskforce::CTaskForceWarMachines *self); /* 0x517830 (thiscall, ret 0) */

#endif
