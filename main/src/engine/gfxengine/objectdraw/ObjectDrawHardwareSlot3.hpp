/*
 * ObjectDrawHardwareSlot3.hpp - the hardware object draw at GfxEngine.dll 0x18C09230 (table position 3 of the object
 * draws, GfxHardwareState::ObjectProcs()[3]). See ObjectDrawHardwareSlot3.cpp for the branches and the arguments it
 * passes to the blit 0x18C0B5C0, the cache helper 0x18C0AC40 and the cached-picture helper 0x18C0BCB0.
 *
 * The names of the object block and of its fields are GUESSES; the offsets are the ones the listing uses.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT3_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARESLOT3_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareSlot3 {
public:
    /* 0x18C09230 (cdecl, six stack arguments, result in al: 1, or 0 when the object has no source row, or when the
     * base record is out of range). queue receives up to two six-dword entries, queueCount points at the queue
     * counter (a signed compare with 0x1FF gates the writes). shadeFactor is the shade of the object; the colour key is shadeFactor * 0x10101. */
    static uint8_t CC_CDECL Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t queue, uint32_t queueCount);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
