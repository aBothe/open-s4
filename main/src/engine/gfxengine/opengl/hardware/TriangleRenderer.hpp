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
class GpuImage;
struct SurfacePixels;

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
    /* a texture without a surface instead, until the next SetTexture; `pixels` is kept by address */
    void SetImage(GpuImage &image, const SurfacePixels &pixels);
    /* source alpha * texel + (1 - source alpha) * target; off: the texel replaces the target */
    void SetAlphaBlend(bool on) { Change(blend, on); }
    /* the vertex's specular colour is added */
    void SetSpecular(bool on) { Change(specular, on); }
    void SetLinearFilter(bool on) { Change(linear, on); }

    /* draws count / 3 triangles; false when the target cannot be drawn to. Inside a batch they are only queued */
    bool Draw(const GfxCacheVertex *vertices, uint32_t count);

    /* between the two, triangles of the same texture and state are drawn with one call, in the order they came; a
     * change of state draws what is queued first. The pixels of a queued texture must not change before EndBatch. */
    void BeginBatch() { batching = true; }
    void EndBatch()
    {
        Submit();
        batching = false;
    }

private:
    static constexpr uint32_t kBatchVertices = 0x2000 * 3;

    void Change(bool &state, bool on)
    {
        if (state != on)
            Submit();
        state = on;
    }
    void Submit(); /* draws the queued triangles */
    bool DrawNow(const GfxCacheVertex *vertices, uint32_t count);

    bool batching = false;
    uint32_t queued = 0;
    GfxCacheVertex queue[kBatchVertices];
    SoftSurface *target;
    SoftSurface *texture = nullptr;
    GpuImage *image = nullptr;
    const SurfacePixels *imagePixels = nullptr;
    int32_t viewportX = 0, viewportY = 0, viewportWidth = 0, viewportHeight = 0;
    bool blend = false;
    bool specular = false;
    bool linear = false;
};

} // namespace engine::gfxengine::opengl

#endif
