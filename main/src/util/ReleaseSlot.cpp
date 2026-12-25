/* util/ReleaseSlot.cpp - 0x403040 (thiscall, ecx = the slot; ret 0): see ReleaseSlot.hpp.
 * Listing: mov esi,ecx; mov eax,[esi]; test eax,eax; je +; push eax; call 0x5AFEF6; add esp,4; mov [esi],0; pop esi; ret. */
#include "util/ReleaseSlot.hpp"

namespace util {

void ReleaseSlot(void **slot)
{
    void *block = *slot;
    if (block != nullptr)
        msvc6::OperatorDelete(block);
    *slot = nullptr;
}

}

/* hook entry point (thiscall) */
void CC_THISCALL S4R_ReleaseSlot(void **slot)
{
    util::ReleaseSlot(slot);
    S4R_NO_TAIL_JUMP();
}
