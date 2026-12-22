/*
 * TextureBatch.hpp - the triangles of one texture slot are batched as vertices; choosing another slot draws the batch,
 * switches the texture, and then the three u/v pairs of the next triangle are written. One function per triangle kind.
 * Both are thiscall on the device object in the original (ret 4).
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_TEXTUREBATCH_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_TEXTUREBATCH_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

class TextureBatch {
public:
    static void SelectFirst(uint8_t *device, int32_t index);      /* 0x18C278C0 */
    static void SelectSecond(uint8_t *device, uint32_t index);    /* 0x18C27AE0 */
};

} // namespace engine::gfxengine::landscape

#endif
