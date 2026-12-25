/*
 * GfxGuiSurfaceTable.hpp - the 14 GUI surface slots (the wrappers at GfxDevice +0x110 and their tables) and 0x18C08560,
 * which blits them.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGUISURFACETABLE_HPP
#define S4R_ENGINE_GFXENGINE_GFXGUISURFACETABLE_HPP

#include "engine/gfxengine/GfxGuiScreenRects.hpp"
#include "msvc6.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxGuiSurfaceEntry.hpp"

namespace engine::gfxengine {

class GfxGuiSurfaceTable {
public:
    static constexpr int32_t kCount = 0xE;

    /* 0x18C08560: cdecl, no arguments; false (in al) when a blit failed, with the rendering stopped. With bit 6 of the
     * configuration's flags clear, every visible surface is blitted onto the final render surface. With it set, only the
     * slots 0 and 1 are used, and slot 0 is the target: the final render surface, then slot 1, are blitted into it. */
    static bool Draw();

    static GfxSurface *Slot(GfxDevice *device, int32_t index)
    { return reinterpret_cast<GfxSurface **>(device->reserved110)[index]; }

    static inline GfxGuiSurfaceEntry s_entries[kCount] = {};   /* 0x18C40A68 */
    static inline uint8_t s_visible[kCount] = {};              /* 0x18C40D50 */
    static inline RECT s_surfaceRects[kCount] = {};            /* 0x18C40D60 */

    static GfxGuiSurfaceEntry &Entry(int32_t index) { return s_entries[index]; }
    static uint8_t &Visible(int32_t index) { return s_visible[index]; }
    /* the clipped rectangles that 0x18C08920 makes of the entry: on the screen, and inside the surface */
    static RECT &ScreenRect(int32_t index) { return s_guiScreenRects[index]; }
    static RECT &SurfaceRect(int32_t index) { return s_surfaceRects[index]; }

private:
    static bool DrawHardware();
    static bool DrawSoftware();
    static bool IsOffScreen(int32_t index);
    static void SetKey(GfxSurface *surface);
    static bool Fail(uint32_t hr);
};

} /* namespace engine::gfxengine */

#endif
