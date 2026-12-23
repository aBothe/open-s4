/*
 * FoggingState.hpp - the fogging globals of GfxEngine.dll and the two exports that set the fading
 * (SetFoggingUpdateMode 0x18C07CA0, SetFoggingFadingStep 0x18C07C40).
 */
#ifndef S4R_ENGINE_GFXENGINE_FOGGINGSTATE_HPP
#define S4R_ENGINE_GFXENGINE_FOGGINGSTATE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine {

class FoggingState {
public:
    static void SetUpdateMode(uint32_t mode);
    static void SetFadingStep(int32_t step);

private:
    /* 0x18CA11F4: 0xF after SetUpdateMode, the step after SetFadingStep (meaning not known) */
    static int32_t &Unk18CA11F4() { return GAME_VAR(int32_t, 0x18CA11F4); }
    /* 0x18C3A510: the mode of SetUpdateMode, or 0xFFFF3CB0 (-50000) (meaning not known) */
    static uint32_t &UpdateMode() { return GAME_VAR(uint32_t, 0x18C3A510); }
    static int32_t &LastFadingStep() { return GAME_VAR(int32_t, 0x18C40A64); }
};

} // namespace engine::gfxengine

#endif
