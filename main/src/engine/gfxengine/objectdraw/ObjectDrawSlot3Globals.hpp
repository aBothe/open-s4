/*
 * ObjectDrawSlot3Globals.hpp - the GfxEngine.dll globals of the software object draw at 0x18C17350 that
 * ObjectDrawGlobals.hpp does not have. The addresses are in the comments; the names are GUESSES.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT3GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT3GLOBALS_HPP

#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawSlot3Globals {
    /* 0x18C337BC: mask of the dithered draw; a source column whose cols counter ANDs with it is skipped (no pixel) */
    static const int32_t &DitherMask() { return constants::kDitherMask; }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
