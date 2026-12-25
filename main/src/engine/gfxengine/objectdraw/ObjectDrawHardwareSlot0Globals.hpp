/*
 * ObjectDrawHardwareSlot0Globals.hpp - the two GfxEngine.dll constants of the hardware object draw 0x18C08C50
 * (ObjectDrawHardwareSlot0) that the software draw does not read. The other globals it uses (clip limits, scale factor,
 * extent table, record tables, scratch blocks) are in ObjectDrawSlot0Globals.hpp. Names are GUESSES from their use.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT0GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT0GLOBALS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawHardwareSlot0Globals {
    /* 0x18C331BC: the float the draw compares the zoom factor with; below it the scaled pass (flag 0x40) is used */
    static float &SizeLimit() { return GAME_VAR(float, 0x18C331BC); }
    /* 0x18C336C8: a float 0.0 that the extent test of the list queues and the draw compares the row end with */
    static float &LowerBound() { return GAME_VAR(float, 0x18C336C8); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
