/*
 * GlContext.hpp - GlContext: the one OpenGL context, on the game window. The presenter and the hardware devices share
 * it. One instance, used by the graphics thread only. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_GLCONTEXT_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_GLCONTEXT_HPP

#include <windows.h>
#include <stdint.h>

namespace engine::gfxengine::opengl {

class GlContext {
public:
    static GlContext &Instance();

    /* makes the context current, creating it for `hwnd` (again when the window changed); false without OpenGL */
    bool Use(HWND hwnd);
    /* changes with every new context: the names of textures and framebuffers of an older one are gone */
    uint32_t Generation() const { return generation; }
    HDC Dc() const { return dc; }

private:
    bool Create(HWND hwnd);

    HWND window = NULL;
    HDC dc = NULL;
    HGLRC context = NULL;
    uint32_t generation = 0;
    bool failed = false;
};

} // namespace engine::gfxengine::opengl

#endif
