/*
 * Grid.hpp - the landscape grid parameters of GfxEngine.dll: the software triangle routine clips against them.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_GRID_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_GRID_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

class Grid {
public:
    /* 0x18C2E89A: cdecl; stores the target, the two clip sizes (minus one, as float) and the pitch */
    static void Set(uint32_t target, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t pitch);

    /* the variables of the DLL (0x18C3A72C..0x18C3A738), with its initial values */
    static inline uint32_t s_target = 0;     /* address of the 16-bit target surface */
    static inline uint32_t s_pitch = 1280;   /* bytes per target row */
    static inline float s_width = 320.0f;    /* upper clip bound of x */
    static inline float s_height = 240.0f;   /* upper clip bound of y */
};

} // namespace engine::gfxengine::landscape

#endif
