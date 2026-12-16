/* game/ai/taskforce/CTaskForceWarMachines.hpp - CTaskForceWarMachines (RTTI name; vtable 0x5F7708): the war machine task force.
   Its vtable slot 9 (0x5176D0, IsAddEntityOk) reads this (+0x0C, the member count) and the entity's kind, so it is a member
   function (thiscall, one stack argument, ret 4). Slot 2 is the scalar deleting destructor (0x515300, ScalarDtor); slot 10
   (0x517830) is not rebuilt yet. The base of this class is not decoded yet, so the class is declared without one. Namespace game::ai::taskforce. */
#ifndef S4R_CTASKFORCEWARMACHINES_HPP
#define S4R_CTASKFORCEWARMACHINES_HPP

#include "msvc6.h"

namespace game::ai::taskforce {

#define VTBL_CTaskForceWarMachines ((const void *)0x005F7708)

/* the object kind (the nibble from AIObjectTable) that a war machine task force takes */
#define AI_TF_WAR_MACHINE_KIND     8

/* the member limit of a war machine task force: a new member is accepted while memberCount is below this */
#define AI_TF_WAR_MACHINE_LIMIT    1

class CTaskForceWarMachines {
public:
    /* 0x5176D0 (vtable slot 9, thiscall, one stack argument (the entity id), ret 4). An entity whose kind is a war machine (8)
       is accepted while memberCount is below the limit. A kind other than 8 logs "... is not a war machine!" (0x508FA0) and
       returns false. Kind 8 at the limit logs "... Entity limit reached!" and returns false. */
    bool IsAddEntityOk(uint32_t entity);

    /* 0x515300 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. It runs the
       shared destructor body (the CAITaskForceEx vtable, then the base body 0x514720) and frees the object when flags & 1. */
    CTaskForceWarMachines *ScalarDtor(uint32_t flags);

    uint8_t unknown00[0x0C];  /* +0x00: the vtable pointer and the fields before the count, not decoded */
    int32_t memberCount;      /* +0x0C: the members taken so far, checked against AI_TF_WAR_MACHINE_LIMIT */
};

static_assert(offsetof(CTaskForceWarMachines, memberCount) == 0x0C, "CTaskForceWarMachines::memberCount");

} /* namespace game::ai::taskforce */

/* hook entry points (CTaskForceWarMachines.cpp) */
game::ai::taskforce::CTaskForceWarMachines *CC_THISCALL S4R_CTaskForceWarMachines_ScalarDtor_515300(game::ai::taskforce::CTaskForceWarMachines *self, uint32_t flags); /* 0x515300 (thiscall, ret 4) */
bool CC_THISCALL S4R_CTaskForceWarMachines_IsAddEntityOk_5176D0(game::ai::taskforce::CTaskForceWarMachines *self, uint32_t entity); /* 0x5176D0 (thiscall, ret 4) */

#endif
