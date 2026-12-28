/* game/unnamed/UnownedEmptyMethods_Sweep1.hpp - empty thiscall methods of game code whose owner is not known: each original only
 * returns and drops its stack arguments. 0x413BA0 lies between CAnimal methods (0x413B80, 0x413BB0) and 0x41A750 between CPile
 * methods (0x41A840 is CPile::HandleRoleEvent); both are unreferenced by any call or vtable slot found, so the owners are guesses.
 * The hook entries are declared at the bottom. */
#ifndef S4R_GAME_UNNAMED_UNOWNEDEMPTYMETHODS_SWEEP1_HPP
#define S4R_GAME_UNNAMED_UNOWNEDEMPTYMETHODS_SWEEP1_HPP

#include "msvc6.h"

namespace game::unnamed {

/* 0x413BA0 (thiscall, three stack arguments; ret 0xC): does nothing. */
void EmptyMethodWithThreeArguments(void *self, uint32_t firstArgument, uint32_t secondArgument, uint32_t thirdArgument);

/* 0x41A750 (thiscall, two stack arguments; ret 8): does nothing. */
void EmptyMethodWithTwoArguments(void *self, uint32_t firstArgument, uint32_t secondArgument);

} /* namespace game::unnamed */

/* hook entries */
void CC_THISCALL S4R_EmptyMethodWithThreeArguments_413BA0(void *self, uint32_t firstArgument, uint32_t secondArgument, uint32_t thirdArgument); /* 0x413BA0 */
void CC_THISCALL S4R_EmptyMethodWithTwoArguments_41A750(void *self, uint32_t firstArgument, uint32_t secondArgument); /* 0x41A750 */

#endif
