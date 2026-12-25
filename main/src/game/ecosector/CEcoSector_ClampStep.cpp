/* game/ecosector/CEcoSector_ClampStep.cpp - hook wrapper of CEcoSector::ClampStep (0x49BCF0) */
#include "game/ecosector/CEcoSector.hpp"

/* 0x49BCF0 (thiscall on ecx, which the original ignores; three stack arguments word, byteValue and amount; ret 0xC): the hook
   wrapper of CEcoSector::ClampStep. The result is returned in eax as the original does. */
int32_t CC_THISCALL S4R_CEcoSector_ClampStep(void *self, uint32_t word, int32_t byteValue, int32_t amount)
{
    (void)self;
    const int32_t result = game::ecosector::CEcoSector::ClampStep(word, byteValue, amount);
    S4R_NO_TAIL_JUMP();
    return result;
}
