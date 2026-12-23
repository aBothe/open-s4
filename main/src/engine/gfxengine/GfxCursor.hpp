/*
 * GfxCursor.hpp - GfxCursor: the 0x28-byte software cursor of the device (+0x71C move, +0x744 zoom). Its constructor
 * 0x18C10260 (Construct) and its draw 0x18C104E0 (Blit) are rebuilt; 0x18C10340 (Load) loads the cursor bitmap into
 * its surface. Its position setter 0x18C10290 is GfxCursorPlacement::Set.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCURSOR_HPP
#define S4R_ENGINE_GFXENGINE_GFXCURSOR_HPP

#include <stddef.h>
#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

struct GfxCursor {
    static constexpr int kSize = 32;     /* the bitmap is kSize x kSize */

    GfxSurface *surface;                 /* +0x00 */
    RECT destination;                    /* +0x04 */
    RECT source;                         /* +0x14 */
    uint8_t visible;                     /* +0x24 */
    uint8_t reserved25[3];

    /* 0x18C10260 (thiscall, ret 0): clears every field and returns the cursor itself (eax) */
    GfxCursor *Construct();

    /* 0x18C10340: copies bitmap resource `resourceId` (its low word) into the surface: white (low byte 0xFF) becomes
     * 0xFFFF, black (low byte 0) 0, every other pixel `otherColour`. Errors are traced; nothing is returned. */
    void Load(uint32_t resourceId, GfxSurface *cursorSurface, uint32_t otherColour);

    /* 0x18C104E0 (thiscall, ret 4): when visible and both surfaces exist, Blt of the cursor's surface (source rect
     * `source`) onto `target` at `destination` with DDBLT_KEYSRC; returns the Blt result, 0 when nothing is drawn */
    uint32_t Blit(GfxSurface *target);
};

static_assert(offsetof(GfxCursor, destination) == 0x04, "destination");
static_assert(offsetof(GfxCursor, source) == 0x14, "source");
static_assert(offsetof(GfxCursor, visible) == 0x24, "visible");
static_assert(sizeof(GfxCursor) == 0x28, "GfxCursor size");

/* hook entry of 0x18C10260 (thiscall, ret 0) */
GfxCursor *CC_THISCALL S4R_GfxCursor_Construct(GfxCursor *self);

/* hook entry of 0x18C104E0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_GfxCursor_Blit(GfxCursor *self, GfxSurface *target);

/* hook entry of 0x18C10340 (thiscall, ret 0xC) */
void CC_THISCALL S4R_GfxCursor_Load(GfxCursor *self, uint32_t resourceId, GfxSurface *cursorSurface,
                                    uint32_t otherColour);

} // namespace engine::gfxengine

#endif
