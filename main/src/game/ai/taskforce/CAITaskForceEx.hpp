/* game/ai/taskforce/CAITaskForceEx.hpp - CAITaskForceEx (vtable 0x5F6988): the class the task-force destructors leave
   behind. It derives from CAITaskForce (base 0x54 bytes) and adds no fields. Its scalar deleting destructor is slot 2
   (0x50CB70): it writes this vtable, runs the base body (CAITaskForce::DtorBody, 0x514720) and frees the object when bit 0
   of the flags is set. Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEEX_HPP
#define S4R_CAITASKFORCEEX_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceEx ((const void *)0x005F6988)

class CAITaskForceEx : public CAITaskForce {
public:
    /* 0x50CB70 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForceEx *ScalarDtor(uint32_t flags);
};

static_assert(sizeof(CAITaskForceEx) == 0x54, "CAITaskForceEx size");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceEx.cpp). The task-force wrappers of CAITaskForce.cpp call it too. */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x50CB70 (slot 2, ret 4) */

#endif
