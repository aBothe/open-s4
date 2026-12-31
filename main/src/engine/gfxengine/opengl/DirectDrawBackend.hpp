/*
 * DirectDrawBackend.hpp - DirectDrawBackend: the DirectDraw of the rebuilt GfxEngine, which the rebuild implements
 * itself (surfaces in memory, the picture presented with OpenGL: SoftDirectDraw7, SoftSurface, GlPresenter). The
 * system's ddraw.dll is not used. No original counterpart.
 */
#pragma once

#include "msvc6.h"
#include <stdint.h>

namespace engine::gfxengine::opengl {

class DirectDrawBackend {
public:
    /* DirectDrawCreate and DirectDrawCreateEx */
    static uint32_t CC_STDCALL Create(void *guid, void **directDraw, void *outer);
    static uint32_t CC_STDCALL CreateEx(const void *guid, void **directDraw, const void *iid, void *outer);

    /* Brackets the blits that make up one frame: writes to the primary surface are shown once, at EndFrame. A write
     * outside a frame is shown at once. */
    class Frame {
    public:
        Frame();
        ~Frame();
    };
};

} // namespace engine::gfxengine::opengl
