/*
 * HardwareShadow.hpp - the hook entries of the hardware object draws. Each entry runs the port. With
 * S4REBUILD_DRAWDIFF=N set, every Nth call is compared first: the original and then the port run with the three helpers
 * (HardwareHelpers.hpp) replaced by recorders, the helper calls and all writes are compared, the memory is put back, and
 * the original runs with the real helpers. S4REBUILD_DRAWDIFF_SLOT=0..6 compares only that slot;
 * S4REBUILD_SKIP=ObjectDrawHardware0..6 leaves a port out.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_HARDWARESHADOW_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_HARDWARESHADOW_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class HardwareShadow {
public:
    /* the function to install at the original entry of hardware proc slot Slot (0..6) */
    template <int Slot> static uint8_t CC_CDECL Run(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
