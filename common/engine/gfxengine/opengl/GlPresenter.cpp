/* GlPresenter.cpp - see GlPresenter.hpp. OpenGL 1.1 calls; BGRA pixels are of OpenGL 1.2. */
#include "engine/gfxengine/opengl/GlPresenter.hpp"
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/PixelTransfer.hpp"
#include "engine/gfxengine/opengl/quirks/PowerOfTwoTextureQuirk.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"
#include "util/Log.hpp"

namespace engine::gfxengine::opengl {

void GlPresenter::Upload(SoftSurface &surface)
{
    const uint32_t *wide = PixelTransfer::Widen(reinterpret_cast<const uint16_t *>(surface.Bits()), surface.Pitch() / 2,
                                                surface.Width(), surface.Height(), surface.Is555());
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    uint32_t width = surface.Width(), height = surface.Height();
    if (GlApi::Get().powerOfTwoTexturesOnly) { /* quirk: the picture then fills only a part of the texture */
        width = quirks::PowerOfTwoTextureQuirk::TextureSide(width);
        height = quirks::PowerOfTwoTextureQuirk::TextureSide(height);
    }
    if (width != textureWidth || height != textureHeight) {
        textureWidth = width;
        textureHeight = height;
        glGetError(); /* drop what is left of earlier calls */
        glTexImage2D(GL_TEXTURE_2D, 0, GlApi::kRgb8, width, height, 0, GlApi::kBgra, GlApi::kUnsignedInt8888Rev,
                     nullptr);
        const GLenum error = glGetError();
        if (error != GL_NO_ERROR) /* the window stays white */
            S4R_Log("OpenGL: screen texture %u x %u rejected, error 0x%04X", width, height, error);
    }
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, surface.Width(), surface.Height(), GlApi::kBgra,
                    GlApi::kUnsignedInt8888Rev, wide);
}

void GlPresenter::Show(HWND hwnd, SoftSurface &surface)
{
    GlContext &context = GlContext::Instance();
    if (!context.Use(hwnd))
        return;
    /* a picture that is only on the GPU is drawn from its own texture, without a read back */
    const bool onGpu = surface.OnGpu();
    if (generation != context.Generation()) {
        generation = context.Generation();
        textureWidth = textureHeight = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GlApi::kClampToEdge);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GlApi::kClampToEdge);
    }
    /* the state a device may have left: a renderer keeps its target bound */
    if (GlApi::Get().bindFramebuffer != nullptr)
        GlApi::Get().bindFramebuffer(GlApi::kFramebuffer, 0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

    RECT client;
    POINT origin = {0, 0};
    if (!VirtualScreen::GetClientRect(hwnd, &client) || !VirtualScreen::ClientToScreen(hwnd, &origin)
        || client.right <= 0 || client.bottom <= 0)
        return;

    /* where the picture goes in the window: all of it, or the virtual screen's part of the desktop with black bars */
    RECT target = {0, 0, client.right, client.bottom};
    LONG height = client.bottom;
    GLint filter = GL_NEAREST;
    if (VirtualScreen::Enabled()) {
        target = VirtualScreen::Picture();
        height = GetSystemMetrics(SM_CYSCREEN);
        const LONG width = target.right - target.left;
        if (width % static_cast<LONG>(VirtualScreen::Width()) != 0
            || (target.bottom - target.top) % static_cast<LONG>(VirtualScreen::Height()) != 0)
            filter = GL_LINEAR; /* nearest would make some columns or rows wider than others */
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    const uint32_t pictureWidth = surface.Width(), pictureHeight = surface.Height();
    if (onGpu) {
        surface.BindAsTexture();
    } else {
        Upload(surface);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    /* with PowerOfTwoTextureQuirk the uploaded picture fills only a part of the screen texture */
    const uint32_t sampledWidth = onGpu ? pictureWidth : textureWidth;
    const uint32_t sampledHeight = onGpu ? pictureHeight : textureHeight;
    const float left = static_cast<float>(origin.x) / sampledWidth;
    const float top = static_cast<float>(origin.y) / sampledHeight;
    const float right = static_cast<float>(origin.x + client.right) / sampledWidth;
    const float bottom = static_cast<float>(origin.y + client.bottom) / sampledHeight;
    glViewport(target.left, height - target.bottom, target.right - target.left, target.bottom - target.top);
    glBegin(GL_QUADS);
    glTexCoord2f(left, top);
    glVertex2f(-1.0f, 1.0f);
    glTexCoord2f(right, top);
    glVertex2f(1.0f, 1.0f);
    glTexCoord2f(right, bottom);
    glVertex2f(1.0f, -1.0f);
    glTexCoord2f(left, bottom);
    glVertex2f(-1.0f, -1.0f);
    glEnd();
    if (onGpu) { /* the renderers expect their pictures unfiltered */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    SwapBuffers(context.Dc());
    ValidateRect(hwnd, NULL);
}

} // namespace engine::gfxengine::opengl
