/* game/TypeTokenCheck.cpp - 0x410590 (the five-token test), 0x423870 and 0x4238B0 (the token resolvers).
 * Listing of 0x410590: cmp ecx,0xA32B30 / je -> mov eax,1 / ... / xor eax,eax; ret.
 * Listing of 0x423870 (= 0x4238B0): mov eax,[esp+8]; mov edx,[esp+4]; push 1; push eax; push edx; call 0x590170 (this is
 * still ecx, the caller's this); then the five compares, each equal -> mov eax,0xA32AC8; the result is left in eax otherwise. */
#include "s4.h"
#include "game/TypeTokenCheck.hpp"
#include "game/COwnedObjectList.hpp"
#include "game/TypeTokens.hpp"

namespace {

uint32_t ResolveWithCallee(void *self, uint32_t a, uint32_t b)
{
    const uint32_t result = static_cast<game::COwnedObjectList *>(self)->NamedElement(
        reinterpret_cast<const char *>(a), static_cast<int32_t>(b), reinterpret_cast<void *>(1u));
    if (game::TypeTokens::IsKnown(result)) {
        return game::TypeTokens::Canonical();
    }
    return result;
}

} /* namespace */

int32_t CC_FASTCALL S4R_IsKnownTypeToken_410590(uint32_t value)
{
    return game::TypeTokens::IsKnown(value) ? 1 : 0;
}

uint32_t CC_THISCALL S4R_ResolveTypeToken_423870(void *self, uint32_t a, uint32_t b)
{
    return ResolveWithCallee(self, a, b);
}

uint32_t CC_THISCALL S4R_ResolveTypeToken_4238B0(void *self, uint32_t a, uint32_t b)
{
    return ResolveWithCallee(self, a, b);
}
