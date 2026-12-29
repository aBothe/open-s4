/* engine/GfxGuiSurfaceDescription.hpp - GFX_ENGINE_GUI_SURFACE_DESCRIPTION of GfxEngine.dll, as the slideshow fills it
 * (the global at 0x007B89F0; the original writes +0x00 to +0x10 and leaves +0x14 alone) */
#ifndef S4R_GFXGUISURFACEDESCRIPTION_HPP
#define S4R_GFXGUISURFACEDESCRIPTION_HPP

#include <stdint.h>

namespace engine {
struct GfxGuiSurfaceDescription {
    uint32_t unk00;   /* +0x00: zero in the slideshow (its meaning is not known) */
    uint32_t unk04;   /* +0x04: zero */
    int32_t  width;   /* +0x08: IGfxEngine::GetOutputWidth() */
    int32_t  height;  /* +0x0C: IGfxEngine::GetOutputHeight() */
    uint32_t flags;   /* +0x10: zero (the original stores the dword 0, then its low byte al, which is 0 too) */
};
}
static_assert(sizeof(engine::GfxGuiSurfaceDescription) == 0x14, "GfxGuiSurfaceDescription is 0x14 bytes");

#endif
