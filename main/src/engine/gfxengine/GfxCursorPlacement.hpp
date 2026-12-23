/*
 * GfxCursorPlacement.hpp - 0x18C10290: puts a software cursor (GfxCursor) at a screen position.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCURSORPLACEMENT_HPP
#define S4R_ENGINE_GFXENGINE_GFXCURSORPLACEMENT_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxCursor.hpp"

namespace engine::gfxengine {

class GfxCursorPlacement {
public:
    /* the cursor object kept as raw bytes in the device (GfxDevice::cursor71C, cursor744) */
    static GfxCursor &From(uint8_t *storage) { return *reinterpret_cast<GfxCursor *>(storage); }

    /* 0x18C10290 (thiscall on the cursor object, ret 0xC): a 32 x 32 square from (x - 8, y - 8), clipped to the
     * render size; `source` is the left, top, width and height of the part of the bitmap that is drawn. */
    static void Set(GfxCursor &cursor, int x, int y, bool visible);
};

} // namespace engine::gfxengine

#endif
