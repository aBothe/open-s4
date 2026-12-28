/*
 * ObjectDrawHardwareSlot5.hpp - the hardware object draw at GfxEngine.dll 0x18C0AB30 (table position 5 of the object draws,
 * the table at 0x18C7673C). See ObjectDrawHardwareSlot5.cpp for the arguments it passes to the cached-picture helper.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT5_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT5_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareSlot5 {
public:
    /* 0x18C0AB30 (cdecl, six stack arguments, result in al: 1, or 0 when the unscaled source row 0x18C76758 is NULL) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
