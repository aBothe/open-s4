/**
 * @file CCatapult.cpp
 * @brief CCatapult (RTTI, primary vtable 0x5C9D58, derived from CVehicle)
 * @details
 *   Partial: virtual slots 31 (0x463DD0), 34 (0x463DE0) and 57 (0x463800). The mixin sub-object at +0xB0 is in
 *   CCatapultMixin.cpp. The rest of the class (the constructor 0x463700, slots 1 to 5, 27, 33, 35, 36, 47, 56 and the
 *   others) is not rebuilt yet.
 */

#include "msvc6.h"
#include "s4.h"
#include "game/objects/CCatapult.hpp"

namespace game::simulation {

/* 0x463DD0 (thiscall, one argument, not read; ret 4): virtual slot 31 */
void CCatapult::ClearIndex(uint32_t unusedA)
{
    (void)unusedA;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xCC) = 0;
}

/* 0x463DE0 (thiscall, two arguments, not read; ret 8): virtual slot 34 */
void CCatapult::ClearIndexWithArgs(uint32_t unusedA, uint32_t unusedB)
{
    (void)unusedA;
    (void)unusedB;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xCC) = 0;
}

/* 0x463800 (thiscall, no arguments; ret 0; returns 4): virtual slot 57 */
int CCatapult::ConstantFour()
{
    return 4;
}

}

CC_THISCALL void S4R_CCatapult_ClearIndex(game::simulation::CCatapult *self, uint32_t unusedA)
{
    self->ClearIndex(unusedA);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

CC_THISCALL void S4R_CCatapult_ClearIndexWithArgs(game::simulation::CCatapult *self, uint32_t unusedA, uint32_t unusedB)
{
    self->ClearIndexWithArgs(unusedA, unusedB);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
}

CC_THISCALL int S4R_CCatapult_ConstantFour(game::simulation::CCatapult *self)
{
    return self->ConstantFour();
}
