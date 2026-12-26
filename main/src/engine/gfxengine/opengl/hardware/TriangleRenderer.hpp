/*
 * TriangleRenderer.hpp - TriangleRenderer: the hardware renderer of GfxEngine. It draws textured triangle lists of
 * transformed vertices into one surface with OpenGL. The device object keeps two, one for the landscape and one for the
 * objects (+0x14 and +0x18, where the original keeps two IDirect3DDevice7). No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_TRIANGLERENDERER_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_TRIANGLERENDERER_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxCacheVertex.hpp"

namespace engine::gfxengine::opengl {

class SoftSurface;

class TriangleRenderer {
public:
    /* `target` and the textures are surfaces of the rebuild's DirectDraw (the engine's void * of the wrapped surface);
     * both are kept with a reference */
    explicit TriangleRenderer(void *target);
    ~TriangleRenderer();
    TriangleRenderer(const TriangleRenderer &) = delete;
    TriangleRenderer &operator=(const TriangleRenderer &) = delete;

    /* drawing is limited to this rectangle of the target */
    void SetViewport(int32_t x, int32_t y, int32_t width, int32_t height);
    void SetTexture(void *surface); /* NULL: untextured */
    /* source alpha * texel + (1 - source alpha) * target; off: the texel replaces the target */
    void SetAlphaBlend(bool on) { blend = on; }
    /* the vertex's specular colour is added */
    void SetSpecular(bool on) { specular = on; }
    void SetLinearFilter(bool on) { linear = on; }

    /* draws count / 3 triangles; false when the target cannot be drawn to */
    bool Draw(const GfxCacheVertex *vertices, uint32_t count);

private:
    SoftSurface *target;
    SoftSurface *texture = nullptr;
    int32_t viewportX = 0, viewportY = 0, viewportWidth = 0, viewportHeight = 0;
    bool blend = false;
    bool specular = false;
    bool linear = false;
};

} // namespace engine::gfxengine::opengl

#endif
