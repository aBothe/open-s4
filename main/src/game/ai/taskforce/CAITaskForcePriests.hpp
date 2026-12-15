/* game/ai/taskforce/CAITaskForcePriests.hpp - CAITaskForcePriests (vtable 0x5F7844): the priest task force, derived from
   CAITaskForce. Its vtable slots 9 (0x516DA0, IsAddEntityOk) and 10 (0x516DD0, not rebuilt yet) are the family's own; the rest
   are the base's. IsAddEntityOk takes no object (no this): it is a static member. Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTS_HPP
#define S4R_CAITASKFORCEPRIESTS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForcePriests ((const void *)0x005F7844)

/* the object kind (the nibble from AIObjectTable) that a priest task force takes */
#define AI_TF_PRIEST_KIND        6

class CAITaskForcePriests : public CAITaskForce {
public:
    /* 0x516DA0 (vtable slot 9, stdcall, one argument (the entity id), ret 4): true when the entity's kind is a priest (6);
       otherwise it logs "CAITaskForcePriests::IsAddEntityOk(): Entity %i is not a priest!" (0x508FA0) and returns false. */
    static bool IsAddEntityOk(uint32_t entity);
};

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriests.cpp) */
bool CC_STDCALL S4R_CAITaskForcePriests_IsAddEntityOk_516DA0(uint32_t entity); /* 0x516DA0 (stdcall, ret 4) */

#endif
