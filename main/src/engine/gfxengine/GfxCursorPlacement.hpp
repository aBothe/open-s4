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
     * render size; `source` is the left, top, width and height of the part of the bitmap that is drawn. `visible` is
     * stored as the raw byte. Returns the value the original leaves in eax: the last clip that applied (left, top,
     * right, bottom in that priority), else the bottom edge. */
    static uint32_t Set(GfxCursor &cursor, int x, int y, uint8_t visible);
};

/* hook entry of 0x18C10290 (thiscall on the cursor, ret 0xC; the stack dword `visible` is stored as its low byte) */
uint32_t CC_THISCALL S4R_GfxCursorPlacement_Set(GfxCursor *cursor, int x, int y, uint32_t visible);

} // namespace engine::gfxengine

#endif
