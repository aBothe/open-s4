/* game/TypeTokenCheck.cpp - 0x410590 (the five-token test), 0x423870 and 0x4238B0 (the token resolvers).
 * Listing of 0x410590: cmp ecx,0xA32B30 / je -> mov eax,1 / ... / xor eax,eax; ret.
 * Listing of 0x423870 (= 0x4238B0): mov eax,[esp+8]; mov edx,[esp+4]; push 1; push eax; push edx; call 0x590170 (this is
 * still ecx, the caller's this); then the five compares, each equal -> mov eax,0xA32AC8; the result is left in eax otherwise. */
#include "s4.h"
#include "game/TypeTokenCheck.hpp"
#include "game/COwnedObjectList.hpp"

namespace {

const uint32_t kTokenA = 0x00A32B30u;
const uint32_t kTokenB = 0x00A32AC8u;
const uint32_t kTokenC = 0x00A32A68u;
const uint32_t kTokenD = 0x00A32B08u;
const uint32_t kTokenE = 0x00A32A98u;
const uint32_t kCanonicalToken = kTokenB;


bool IsKnownToken(uint32_t value)
{
    return value == kTokenA || value == kTokenB || value == kTokenC || value == kTokenD || value == kTokenE;
}

uint32_t ResolveWithCallee(void *self, uint32_t a, uint32_t b)
{
    const uint32_t result = static_cast<game::COwnedObjectList *>(self)->NamedElement(
        reinterpret_cast<const char *>(a), static_cast<int32_t>(b), reinterpret_cast<void *>(1u));
    if (IsKnownToken(result)) {
        return kCanonicalToken;
    }
    return result;
}

} /* namespace */

int32_t CC_FASTCALL S4R_IsKnownTypeToken_410590(uint32_t value)
{
    return IsKnownToken(value) ? 1 : 0;
}

uint32_t CC_THISCALL S4R_ResolveTypeToken_423870(void *self, uint32_t a, uint32_t b)
{
    return ResolveWithCallee(self, a, b);
}

uint32_t CC_THISCALL S4R_ResolveTypeToken_4238B0(void *self, uint32_t a, uint32_t b)
{
    return ResolveWithCallee(self, a, b);
}
