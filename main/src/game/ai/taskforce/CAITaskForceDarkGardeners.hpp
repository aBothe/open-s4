/* game/ai/taskforce/CAITaskForceDarkGardeners.hpp - CAITaskForceDarkGardeners (RTTI name; vtable 0x5F76A0): the dark gardener
   task force, derived from CAITaskForceEx. Its vtable slots: 2 the scalar deleting destructor (0x515360, the base's), 8 Assign
   (0x517A20, the kind assignment AssignKind), 10 StepState (0x5179D0, the tick of CAITaskForceEx::Tick). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEDARKGARDENERS_HPP
#define S4R_CAITASKFORCEDARKGARDENERS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

class CAITaskForceDarkGardeners : public CAITaskForceEx {
public:
    CAITaskForceDarkGardeners() {}

    /* slot 8 (0x517A20, thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the kind assignment (AssignKind) */
    bool Assign(uint32_t kind, uint32_t id, uint32_t bits) override;
    /* slot 10 (0x5179D0, thiscall, ret 0): the tick (CAITaskForceEx::Tick) */
    void StepState() override;
};

static_assert(sizeof(CAITaskForceDarkGardeners) == 0x60, "CAITaskForceDarkGardeners size");

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceDarkGardeners.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515330 (thiscall, ret 4) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor_515360(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515360 (slot 2, ret 4) */

#endif
