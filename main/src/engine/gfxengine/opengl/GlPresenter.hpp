/*
 * GlPresenter.hpp - GlPresenter: shows a 16 bit surface in the game window with OpenGL. The surface is the whole
 * screen; the window shows the part under its client area. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_GLPRESENTER_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_GLPRESENTER_HPP

#include <windows.h>
#include <stdint.h>

namespace engine::gfxengine::opengl {

class SoftSurface;

class GlPresenter {
public:
    void Show(HWND hwnd, SoftSurface &surface);

private:
    void Upload(SoftSurface &surface);

    uint32_t generation = 0;
    unsigned texture = 0;
    uint32_t textureWidth = 0;
    uint32_t textureHeight = 0;
};

} // namespace engine::gfxengine::opengl

#endif
