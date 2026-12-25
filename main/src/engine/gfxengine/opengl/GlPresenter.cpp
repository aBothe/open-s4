/* GlPresenter.cpp - see GlPresenter.hpp. Only OpenGL 1.1 calls; the 16 bit pixel types are of OpenGL 1.2. */
#include "engine/gfxengine/opengl/GlPresenter.hpp"
#include <GL/gl.h>
#include "engine/gfxengine/opengl/SoftSurface.hpp"

/* dllmain.cpp (declared in s4.h, which does not go with GL/gl.h) */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine::opengl {

namespace {

constexpr GLenum kBgra = 0x80E1;                  /* GL_BGRA */
constexpr GLenum kUnsignedShort565 = 0x8363;      /* GL_UNSIGNED_SHORT_5_6_5 */
constexpr GLenum kUnsignedShort1555Rev = 0x8366;  /* GL_UNSIGNED_SHORT_1_5_5_5_REV */
constexpr GLint kClampToEdge = 0x812F;            /* GL_CLAMP_TO_EDGE */

} /* namespace */

bool GlPresenter::Attach(HWND hwnd)
{
    if (hwnd == window && context != NULL)
        return true;
    if (context != NULL) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(context);
        ReleaseDC(window, dc);
        context = NULL;
        textureWidth = textureHeight = 0;
    }
    window = hwnd;
    dc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR format = {};
    format.nSize = sizeof format;
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    const int index = ChoosePixelFormat(dc, &format);
    if (index == 0 || !SetPixelFormat(dc, index, &format))
        return false;
    context = wglCreateContext(dc);
    if (context == NULL || !wglMakeCurrent(dc, context))
        return false;

    typedef BOOL(WINAPI * SwapIntervalFn)(int);
    const SwapIntervalFn swapInterval = reinterpret_cast<SwapIntervalFn>(
        reinterpret_cast<void *>(wglGetProcAddress("wglSwapIntervalEXT")));
    if (swapInterval != NULL)
        swapInterval(0); /* as the original's asynchronous blit: no wait for the vertical blank */

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kClampToEdge);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kClampToEdge);
    glEnable(GL_TEXTURE_2D);
    S4R_Log("OpenGL: %s, %s", reinterpret_cast<const char *>(glGetString(GL_RENDERER)),
            reinterpret_cast<const char *>(glGetString(GL_VERSION)));
    return true;
}

void GlPresenter::Show(HWND hwnd, const SoftSurface &surface)
{
    if (failed)
        return;
    if (!Attach(hwnd)) {
        failed = true;
        S4R_Log("OpenGL: no context for the game window (error %lu)", GetLastError());
        return;
    }
    if (wglGetCurrentContext() != context && !wglMakeCurrent(dc, context))
        return;

    RECT client;
    POINT origin = {0, 0};
    if (!GetClientRect(hwnd, &client) || !ClientToScreen(hwnd, &origin) || client.right <= 0 || client.bottom <= 0)
        return;

    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, static_cast<GLint>(surface.Pitch() / 2));
    const GLenum layout = surface.Is555() ? kBgra : GL_RGB;
    const GLenum type = surface.Is555() ? kUnsignedShort1555Rev : kUnsignedShort565;
    if (surface.Width() != textureWidth || surface.Height() != textureHeight) {
        textureWidth = surface.Width();
        textureHeight = surface.Height();
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureWidth, textureHeight, 0, layout, type, surface.Bits());
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, textureWidth, textureHeight, layout, type, surface.Bits());
    }

    const float left = static_cast<float>(origin.x) / textureWidth;
    const float top = static_cast<float>(origin.y) / textureHeight;
    const float right = static_cast<float>(origin.x + client.right) / textureWidth;
    const float bottom = static_cast<float>(origin.y + client.bottom) / textureHeight;
    glViewport(0, 0, client.right, client.bottom);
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
    SwapBuffers(dc);
    ValidateRect(hwnd, NULL);
}

} // namespace engine::gfxengine::opengl
