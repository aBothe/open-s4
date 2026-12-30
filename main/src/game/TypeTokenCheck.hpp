/* game/TypeTokenCheck.hpp - the token test of 0x410590 and the two resolvers of 0x423870 and 0x4238B0 (TypeTokenCheck.cpp).
 * 0x410590 (no owner class; the value comes in ecx, no stack arguments, ret 0): returns 1 when the value is one of the five
 * tokens (TypeTokens; 0xA32B30, 0xA32AC8, 0xA32A68, 0xA32B08, 0xA32A98 in the exe), else 0.
 * 0x423870 and 0x4238B0 (thiscall with two stack arguments, ret 8; both copies are the same code): call 0x590170 (thiscall,
 * ret 12) with this, the two arguments and 1; when its result is one of the five tokens the result is TypeTokens::Canonical(), else the
 * result itself is returned. Owner class of the this pointer: unknown (guess by use: a type/record lookup). */
#ifndef S4R_GAME_TYPETOKENCHECK_HPP
#define S4R_GAME_TYPETOKENCHECK_HPP

#include "s4.h"

int32_t CC_FASTCALL S4R_IsKnownTypeToken_410590(uint32_t value); /* 0x410590, fastcall-like: value in ecx; ret 0 */
uint32_t CC_THISCALL S4R_ResolveTypeToken_423870(void *self, uint32_t a, uint32_t b); /* 0x423870; ret 8 */
uint32_t CC_THISCALL S4R_ResolveTypeToken_4238B0(void *self, uint32_t a, uint32_t b); /* 0x4238B0; ret 8 */

#endif
