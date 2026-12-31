/* TriangleRenderer.cpp - see TriangleRenderer.hpp. */
#include "engine/gfxengine/opengl/hardware/TriangleRenderer.hpp"
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/hardware/GpuImage.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"
#include <string.h>
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"

namespace engine::gfxengine::opengl {

namespace {

/* a vertex colour 0xAARRGGBB as OpenGL takes it: red in the lowest byte */
uint32_t RedFirst(uint32_t colour)
{
    return (colour & 0xFF00FF00u) | (colour >> 16 & 0xFFu) | (colour & 0xFFu) << 16;
}

/* the diffuse and specular colours of `count` vertices, in turn, red first. GL_BGRA as the size of a colour array, which
 * would read the vertices as they are, needs OpenGL 3.2: an older driver rejects the call, leaves the pointer NULL and
 * crashes in the draw. */
const uint32_t *RedFirstColours(const GfxCacheVertex *vertices, uint32_t count)
{
    static uint32_t *colours = nullptr;
    static uint32_t capacity = 0;
    if (count > capacity) {
        delete[] colours;
        capacity = count;
        colours = new uint32_t[capacity * 2];
    }
    for (uint32_t i = 0; i < count; ++i) {
        colours[i * 2] = RedFirst(vertices[i].diffuse);
        colours[i * 2 + 1] = RedFirst(vertices[i].specular);
    }
    return colours;
}

} /* namespace */

TriangleRenderer::TriangleRenderer(void *renderTarget)
    : target(static_cast<SoftSurface *>(static_cast<IDirectDrawSurface7 *>(renderTarget)))
{
    target->AddRef();
}

TriangleRenderer::~TriangleRenderer()
{
    SetTexture(nullptr);
    target->Release();
}

void TriangleRenderer::SetViewport(int32_t x, int32_t y, int32_t width, int32_t height)
{
    viewportX = x;
    viewportY = y;
    viewportWidth = width;
    viewportHeight = height;
}

void TriangleRenderer::SetTexture(void *surface)
{
    SoftSurface *next = static_cast<SoftSurface *>(static_cast<IDirectDrawSurface7 *>(surface));
    if (next != texture || image != nullptr)
        Submit();
    image = nullptr;
    if (next != nullptr)
        next->AddRef();
    if (texture != nullptr)
        texture->Release();
    texture = next;
}

void TriangleRenderer::SetImage(GpuImage &next, const SurfacePixels &pixels)
{
    if (image == &next)
        return;
    SetTexture(nullptr);
    Submit();
    image = &next;
    imagePixels = &pixels;
}

bool TriangleRenderer::Draw(const GfxCacheVertex *vertices, uint32_t count)
{
    count -= count % 3;
    if (!batching || count > kBatchVertices)
    {
        Submit();
        return DrawNow(vertices, count);
    }
    if (queued + count > kBatchVertices)
        Submit();
    memcpy(queue + queued, vertices, count * sizeof(GfxCacheVertex));
    queued += count;
    return true;
}

void TriangleRenderer::Submit()
{
    if (queued == 0)
        return;
    DrawNow(queue, queued);
    queued = 0;
}

bool TriangleRenderer::DrawNow(const GfxCacheVertex *vertices, uint32_t count)
{
    if (count < 3 || !GlContext::Instance().Use(SoftDisplay::Instance().Window()))
        return true;
    const GlApi &gl = GlApi::Get();
    if (!target->BindAsTarget())
        return false;

    const uint32_t width = target->Width(), height = target->Height();
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, width, 0.0, height, -1.0, 1.0); /* y is not turned: texture row 0 is surface row 0 */
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    /* the engine's coordinates have pixel centres at whole numbers (Direct3D 7); the little less than a half makes a
     * centre that lies on a left or top edge count as inside, as Direct3D does */
    glTranslatef(0.5f - 1.0f / 64.0f, 0.5f - 1.0f / 64.0f, 0.0f);
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewportX, viewportY, viewportWidth, viewportHeight);

    if (texture != nullptr || image != nullptr) {
        if (image != nullptr)
            image->Texture(*imagePixels);
        else
            texture->BindAsTexture();
        glEnable(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        /* colour: texture * diffuse; alpha: the texture's alone */
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GlApi::kCombine);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kCombineRgb, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kSource0Rgb, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kSource1Rgb, GlApi::kPrimaryColor);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kCombineAlpha, GL_REPLACE);
        glTexEnvi(GL_TEXTURE_ENV, GlApi::kSource0Alpha, GL_TEXTURE);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, sizeof(GfxCacheVertex), &vertices->tu);
    } else {
        glDisable(GL_TEXTURE_2D);
    }
    if (blend) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, sizeof(GfxCacheVertex), &vertices->x);
    glEnableClientState(GL_COLOR_ARRAY);
    const uint32_t *colours = RedFirstColours(vertices, count);
    glColorPointer(4, GL_UNSIGNED_BYTE, 2 * sizeof(uint32_t), colours);
    const bool addSpecular = specular && gl.secondaryColorPointer != nullptr;
    if (addSpecular) {
        glEnable(GlApi::kColorSum);
        glEnableClientState(GlApi::kSecondaryColorArray);
        gl.secondaryColorPointer(3, GL_UNSIGNED_BYTE, 2 * sizeof(uint32_t), colours + 1);
    }

    glDrawArrays(GL_TRIANGLES, 0, count);

    if (addSpecular) {
        glDisableClientState(GlApi::kSecondaryColorArray);
        glDisable(GlApi::kColorSum);
    }
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    /* the target stays bound: unbinding after every draw made the driver submit each sprite on its own, which took about
     * half of the frame time of a large scene. GlPresenter binds the window again. */
    target->Drawn();
    return true;
}

} // namespace engine::gfxengine::opengl
