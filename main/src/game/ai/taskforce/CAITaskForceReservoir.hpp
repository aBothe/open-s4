/* game/ai/taskforce/CAITaskForceReservoir.hpp - CAITaskForceReservoir (vtable 0x5F6958), a task force of the reservoir kind,
   namespace game::ai::taskforce, derived from CAITaskForce.
   The vtable's slots: 0 and 1 the base load and save, 2 the base scalar deleting destructor (0x50CB30), 3 the base Delete, 4 the
   base KindCount (0x50CAF0, always -1), 5 the base AddChild, and 10 StepState (0x50CB20), which is empty here. */
#ifndef S4R_CAITASKFORCERESERVOIR_HPP
#define S4R_CAITASKFORCERESERVOIR_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::taskforce {

class CAITaskForceReservoir : public CAITaskForce {
public:
    CAITaskForceReservoir() {}

    /* slot 10 (0x50CB20, thiscall, ret 0): empty; the reservoir has no state to run */
    void StepState() override;
};

static_assert(sizeof(CAITaskForceReservoir) == 0x50, "CAITaskForceReservoir adds no fields");

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceReservoir.cpp, CAITaskForce.cpp) */
int32_t CC_STDCALL S4R_CAITaskForceReservoir_Slot4_50CAF0(void *arg); /* 0x50CAF0 (slot 4, stdcall, ret 4): always -1 */
void CC_THISCALL S4R_CAITaskForceReservoir_Slot10(game::ai::taskforce::CAITaskForceReservoir *self); /* 0x50CB20 (slot 10, ret 0) */

#endif
