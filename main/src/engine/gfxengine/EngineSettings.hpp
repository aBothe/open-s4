/*
 * EngineSettings.hpp - plain setting globals of GfxEngine.dll that RebuiltGfxEngine.cpp reads and writes and that
 * have no other owner. The names come from the exports that store them and from the code that reads them.
 */
#ifndef S4R_ENGINE_GFXENGINE_ENGINESETTINGS_HPP
#define S4R_ENGINE_GFXENGINE_ENGINESETTINGS_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct EngineSettings {
    static uint8_t &IconLayerEnabled() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x89)); }          /* EnableIconLayer */
    static void *&TickCounterAddress() { static void * value = {}; return value; }           /* SetTickCounterAdress */
    /* set when the cooperative level is exclusive fullscreen (the common init); cleared by the constructor */
    static uint8_t &ExclusiveModeSet() { static uint8_t value = {}; return value; }
    static uint8_t &BorderstoneValue() { return GAME_VAR(uint8_t, 0x18C665A0); }          /* SetIndexBorderstone */
    static uint32_t &BorderstoneIndex() { return GAME_VAR(uint32_t, 0x18C665A4); }
};

} // namespace engine::gfxengine

#endif
