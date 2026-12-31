/* GlContext.cpp - see GlContext.hpp. */
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/quirks/SoftwareOnlyQuirk.hpp"
#include <GL/gl.h>

/* GameStart.cpp (declared in s4.h, which does not go with GL/gl.h) */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine::opengl {

GlContext &GlContext::Instance()
{
    static GlContext instance;
    return instance;
}

bool GlContext::Use(HWND hwnd)
{
    if (failed || hwnd == NULL)
        return false;
    if (context != NULL && hwnd == window)
        return wglGetCurrentContext() == context || wglMakeCurrent(dc, context);
    if (!Create(hwnd)) {
        failed = true;
        S4R_Log("OpenGL: no context for the game window (error %lu)", GetLastError());
        return false;
    }
    return true;
}

bool GlContext::Create(HWND hwnd)
{
    if (context != NULL) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(context);
        ReleaseDC(window, dc);
        context = NULL;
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
    ++generation;

    typedef BOOL(WINAPI * SwapIntervalFn)(int);
    const SwapIntervalFn swapInterval = reinterpret_cast<SwapIntervalFn>(
        reinterpret_cast<void *>(wglGetProcAddress("wglSwapIntervalEXT")));
    if (swapInterval != NULL)
        swapInterval(1); /* no more frames than the screen shows; the original's asynchronous blit does not wait */
    S4R_Log("OpenGL: %s, %s", reinterpret_cast<const char *>(glGetString(GL_RENDERER)),
            reinterpret_cast<const char *>(glGetString(GL_VERSION)));
    GLint largest = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &largest);
    const GlApi &api = GlApi::Get();
    S4R_Log("OpenGL: rendering to textures %s, largest texture %d", quirks::SoftwareOnlyQuirk::Needed() ? "no" : "yes",
            static_cast<int>(largest));
    if (api.powerOfTwoTexturesOnly)
        S4R_Log("OpenGL: compatibility quirk for drivers before 2.0: textures with power-of-two sides");
    return true;
}

} // namespace engine::gfxengine::opengl
