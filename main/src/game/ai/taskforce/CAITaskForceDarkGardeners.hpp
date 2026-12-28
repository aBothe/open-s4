/* game/ai/taskforce/CAITaskForceDarkGardeners.hpp - CAITaskForceDarkGardeners (RTTI name; vtable 0x5F76A0): the dark gardener
   task force, derived from CAITaskForce. Its vtable slot 15 (0x515330, deleting destructor) is its own: it sets the base vtable
   0x5F6988 (CAITaskForceEx) and runs the base body (CAITaskForce::DtorBody), and frees the object when bit 0 of the flags is set.
   The other slots come from the base or are hooked elsewhere. The member takes no extra object beyond this. Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEDARKGARDENERS_HPP
#define S4R_CAITASKFORCEDARKGARDENERS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceDarkGardeners ((const void *)EXE_ADDRESS(0x005F76A0))

/* the vtable of the base the destructor leaves behind (CAITaskForceEx) */
#define VTBL_CAITaskForceEx_Base ((uint32_t)EXE_ADDRESS(0x005F6988))

class CAITaskForceDarkGardeners : public CAITaskForceEx {
public:
    /* 0x515330 (vtable slot 15, thiscall, one argument (the flags), ret 4): sets the vtable to 0x5F6988, runs the base body
       (DtorBody), frees the object when bit 0 of flags is set (game_delete, 0x5AFEF6), and returns this. */
    CAITaskForce *ScalarDtor(uint32_t flags);
};

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceDarkGardeners.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515330 (thiscall, ret 4) */

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor_515360(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515360 (slot 2, ret 4) */
#endif
