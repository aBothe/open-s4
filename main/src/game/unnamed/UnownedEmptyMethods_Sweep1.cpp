/**
 * @file UnownedEmptyMethods_Sweep1.cpp
 * @brief game::unnamed empty thiscall methods with no known owner (UnownedEmptyMethods_Sweep1.hpp).
 */
#include "msvc6.h"
#include "game/unnamed/UnownedEmptyMethods_Sweep1.hpp"

namespace game::unnamed {

/* 0x413BA0 (thiscall; ret 0xC): nothing */
void EmptyMethodWithThreeArguments(void *self, uint32_t firstArgument, uint32_t secondArgument, uint32_t thirdArgument)
{
    (void)self;
    (void)firstArgument;
    (void)secondArgument;
    (void)thirdArgument;
}

/* 0x41A750 (thiscall; ret 8): nothing */
void EmptyMethodWithTwoArguments(void *self, uint32_t firstArgument, uint32_t secondArgument)
{
    (void)self;
    (void)firstArgument;
    (void)secondArgument;
}

} /* namespace game::unnamed */

void CC_THISCALL S4R_EmptyMethodWithThreeArguments_413BA0(void *self, uint32_t firstArgument, uint32_t secondArgument, uint32_t thirdArgument)
{
    game::unnamed::EmptyMethodWithThreeArguments(self, firstArgument, secondArgument, thirdArgument);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_EmptyMethodWithTwoArguments_41A750(void *self, uint32_t firstArgument, uint32_t secondArgument)
{
    game::unnamed::EmptyMethodWithTwoArguments(self, firstArgument, secondArgument);
    S4R_NO_TAIL_JUMP();
}
