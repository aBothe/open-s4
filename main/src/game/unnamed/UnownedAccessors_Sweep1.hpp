/* game/unnamed/UnownedAccessors_Sweep1.hpp - small accessors, constant returns and a forwarding method of game code whose owning
 * class is not known (the names describe the code, not a class). Each original is thiscall; the hook entries are declared at the
 * bottom. */
#ifndef S4R_GAME_UNNAMED_UNOWNEDACCESSORS_SWEEP1_HPP
#define S4R_GAME_UNNAMED_UNOWNEDACCESSORS_SWEEP1_HPP

#include "msvc6.h"

namespace game::unnamed {

/* 0x404C80: returns the dword at self + 0x58 (ret 0). */
uint32_t ReadDwordAtFiftyEight(const void *self);

/* 0x4141D0: stores the argument at self + 0xC and returns it in eax (ret 4). */
uint32_t SetDwordAtOffsetTwelve(void *self, uint32_t value);

/* 0x40FC60 and 0x40FC70: return 0x17 (ret 4). */
uint32_t ReturnTwentyThree(const void *self, uint32_t ignoredArgument);

/* 0x41B9C0: returns 0 in eax (ret 4). */
uint32_t ReturnZero(const void *self, uint32_t ignoredArgument);

/* 0x420B40: returns true (ret 8; only al is set). */
bool ReturnTrue(const void *self, uint32_t ignoredFirstArgument, uint32_t ignoredSecondArgument);

/* 0x4075B0: eax = (0x5890D0(self + 4) != 0) as 0 or 1 (ret 0). 0x5890D0 is the flags-word test of the object behind the
 * secondary base. */
uint32_t IsFlagAtSecondBaseSet(void *self);

/* 0x4075A0: the object pointer stored at self + 4 is called through slot 4 of its vtable with ecx = self + 4 and no stack argument;
 * the callee's eax is returned (ret 0 by the callee). Owner unknown: the first dword at self + 4 is taken to be an object pointer. */
uint32_t ForwardThroughVtableSlotFourOfSecondBase(void *self);

} /* namespace game::unnamed */

/* hook entries (thiscall; the stack arguments and ret size are those of the original) */
uint32_t CC_THISCALL S4R_ReadDwordAtFiftyEight_404C80(void *self); /* 0x404C80 */
uint32_t CC_THISCALL S4R_SetDwordAtOffsetTwelve_4141D0(void *self, uint32_t value); /* 0x4141D0 */
uint32_t CC_THISCALL S4R_ReturnTwentyThree_40FC60(void *self, uint32_t ignoredArgument); /* 0x40FC60 */
uint32_t CC_THISCALL S4R_ReturnTwentyThree_40FC70(void *self, uint32_t ignoredArgument); /* 0x40FC70 */
uint32_t CC_THISCALL S4R_ReturnZero_41B9C0(void *self, uint32_t ignoredArgument); /* 0x41B9C0 */
bool CC_THISCALL S4R_ReturnTrue_420B40(void *self, uint32_t ignoredFirstArgument, uint32_t ignoredSecondArgument); /* 0x420B40 */
uint32_t CC_THISCALL S4R_IsFlagAtSecondBaseSet_4075B0(void *self); /* 0x4075B0 */
uint32_t CC_THISCALL S4R_ForwardThroughVtableSlotFourOfSecondBase_4075A0(void *self); /* 0x4075A0 */

#endif
