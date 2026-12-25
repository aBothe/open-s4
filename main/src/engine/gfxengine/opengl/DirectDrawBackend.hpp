/*
 * DirectDrawBackend.hpp - DirectDrawBackend: chooses who implements DirectDraw for the rebuilt GfxEngine. By default it
 * is the rebuild itself (surfaces in memory, the picture presented with OpenGL: SoftDirectDraw7, SoftSurface,
 * GlPresenter); S4REBUILD_OPENGL=0 gives the system's ddraw.dll. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_DIRECTDRAWBACKEND_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_DIRECTDRAWBACKEND_HPP

#include "msvc6.h"
#include <stdint.h>

namespace engine::gfxengine::opengl {

class DirectDrawBackend {
public:
    typedef uint32_t(CC_STDCALL *CreateFn)(void *guid, void **directDraw, void *outer);
    typedef uint32_t(CC_STDCALL *CreateExFn)(const void *guid, void **directDraw, const void *iid, void *outer);

    static bool Enabled();
    /* S4REBUILD_GLHW=1: the backend also has Direct3D (hardware rendering over OpenGL); in work */
    static bool HardwareEnabled();

    /* DirectDrawCreate and DirectDrawCreateEx: the rebuild's when enabled, else the functions given or found in ddraw.dll */
    static CreateFn Create(CreateFn system);
    static CreateExFn CreateEx(CreateExFn system);

    /* Brackets the blits that make up one frame: writes to the primary surface are shown once, at EndFrame. A write
     * outside a frame is shown at once. */
    class Frame {
    public:
        Frame();
        ~Frame();
    };
};

} // namespace engine::gfxengine::opengl

#endif
