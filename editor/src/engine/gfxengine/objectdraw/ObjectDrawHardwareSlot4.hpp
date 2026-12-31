/*
 * ObjectDrawHardwareSlot4.hpp - the hardware object draw at GfxEngine.dll 0x18C0A2C0 (table position 4 of the object draws,
 * the table at 0x18C7673C). See ObjectDrawHardwareSlot4.cpp for the arguments it passes to the cached-picture helper.
 */
#pragma once

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareSlot4 {
public:
    /* 0x18C0A2C0 (cdecl, six stack arguments, result in al: 1, or 0 when the source row 0x18C66540 is NULL) */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth);
};

} /* namespace engine::gfxengine::objectdraw */
