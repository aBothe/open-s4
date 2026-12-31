/*
 * DeltaBodyState.hpp - the stack and registers of the landscape delta draw (0x18C25610) between its blocks.
 * S[N / 4] is [esp+N] after the prologue (sub esp,0xcc and four pushes): the return address is at 0xDC and the two
 * arguments are at 0xE0 and 0xE4. result is the return value of the draw.
 */
#pragma once

#include <stdint.h>

namespace engine::gfxengine::delta {

struct DeltaBodyState {
    uint32_t S[0x120 / 4];
    int32_t eax, ebx, ecx, edx, ebp, edi, esi;
    bool result;
};

} // namespace engine::gfxengine::delta
