/* RowRange.hpp - an inclusive row range of GfxEngine.dll: the fogging range and the row range of the delta draw */
#ifndef S4R_ENGINE_GFXENGINE_ROWRANGE_HPP
#define S4R_ENGINE_GFXENGINE_ROWRANGE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct RowRange {
    int32_t first;
    int32_t last;

    static RowRange &Fogging() { static RowRange value = {2000, -1}; return value; }   /* 0x18C38700, SetFoggingRange */
    static RowRange &DeltaRedraw() { return GAME_VAR(RowRange, (GFX_ADDR(S4R_viewState) + 0x90)); } /* the rows the delta draw redraws */
};

static_assert(sizeof(RowRange) == 8, "RowRange size");

} /* namespace engine::gfxengine */

#endif
