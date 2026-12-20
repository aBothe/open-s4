/*
 * LandscapeBodyState.hpp - the state of the landscape draw body (GfxLandscapeBody.cpp) between its blocks.
 * S[N / 4] is [esp+N] of the body after its prologue (N < 0x110); the registers keep the original's values; cl, al and
 * dl are the row, column and second flags of the tile tests; result is the return value of the draw function.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPEBODYSTATE_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPEBODYSTATE_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct LandscapeBodyState {
    uint32_t S[0x110 / 4];
    int32_t eax, ebx, ecx, edx, ebp, edi, esi;
    uint8_t cl, al, dl;
    bool result;
};

} // namespace engine::gfxengine

#endif
