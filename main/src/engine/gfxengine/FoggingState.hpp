/*
 * FoggingState.hpp - the fogging globals of GfxEngine.dll and the two exports that set the fading
 * (SetFoggingUpdateMode 0x18C07CA0, SetFoggingFadingStep 0x18C07C40).
 */
#ifndef S4R_ENGINE_GFXENGINE_FOGGINGSTATE_HPP
#define S4R_ENGINE_GFXENGINE_FOGGINGSTATE_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine {

class FoggingState {
public:
    static void SetUpdateMode(uint32_t mode);
    static void SetFadingStep(int32_t step);
    /* 0x18CA11F4: 0xF after SetUpdateMode, the step after SetFadingStep (meaning not known) */
    static int32_t &Unk18CA11F4() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_landscapeState) + 0x2C)); }

private:
    /* 0x18C3A510: the mode of SetUpdateMode, or 0xFFFF3CB0 (-50000) (meaning not known) */
    static uint32_t &UpdateMode() { return reinterpret_cast<uint32_t &>(landscape::s_columnCount); }
    static int32_t &LastFadingStep() { static int32_t value = {}; return value; }
};

} // namespace engine::gfxengine

#endif
