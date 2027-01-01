/**
 * @file CAITaskForceReservoir.cpp
 * @brief CAITaskForceReservoir (namespace game::ai::taskforce): slot 4 (0x50CAF0, always -1) and slot 10 (0x50CB20, empty)
 * @details
 *   Slot 4 returns -1 and ignores its argument (stdcall, ret 4); the base KindCount is -1 too, so the reservoir does not
 *   override it. Slot 10 is empty. Slot 2 (0x50CB30, the scalar deleting destructor) is the base's ScalarDtor (CAITaskForce.cpp).
 */
#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"

namespace game::ai::taskforce {

/* 0x50CB20 (slot 10, thiscall, ret 0): empty */
void CAITaskForceReservoir::StepState()
{
}

} /* namespace game::ai::taskforce */

/* 0x50CAF0 (slot 4, stdcall, one argument; ret 4): always -1 */
int32_t CC_STDCALL S4R_CAITaskForceReservoir_Slot4_50CAF0(void *arg)
{
    (void)arg;
    return -1;
}

/* 0x50CB20 (slot 10, thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForceReservoir_Slot10(game::ai::taskforce::CAITaskForceReservoir *self)
{
    self->StepState();
    S4R_NO_TAIL_JUMP();
}
