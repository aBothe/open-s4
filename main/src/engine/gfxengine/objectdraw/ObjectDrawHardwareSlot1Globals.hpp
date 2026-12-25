/*
 * ObjectDrawHardwareSlot1Globals.hpp - the two float constants of the hardware object draw at GfxEngine.dll 0x18C09F30
 * (ObjectDrawHardwareSlot1). The draw reads them from memory, so the addresses are kept. The meanings are GUESSES.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT1GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT1GLOBALS_HPP

#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawHardwareSlot1Globals {
    /* 0x18C331B8: float factor the zoom and the step are multiplied by in a half-size draw (GUESS: 0.5) */
    static const float &HalfFactor() { return constants::kHalf; }
    /* 0x18C336C8: float the height check compares the sum of the height and the y position with (GUESS: 0.0) */
    static const float &HeightFloor() { return constants::kZero; }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
