/* SoftwareOnlyQuirk.cpp - see SoftwareOnlyQuirk.hpp. */
#include "engine/gfxengine/opengl/quirks/SoftwareOnlyQuirk.hpp"
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include <string.h>

/* GameStart.cpp (declared in s4.h, which does not go with GL/gl.h) */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine::opengl::quirks {

namespace {

/* the driver's extensions, several names to a line: what the old driver could do instead */
void LogExtensions()
{
    const char *names = reinterpret_cast<const char *>(glGetString(GL_EXTENSIONS));
    char line[201];
    unsigned length = 0;
    while (names != nullptr && *names != '\0') {
        const unsigned name = static_cast<unsigned>(strcspn(names, " "));
        if (length != 0 && length + 1 + name >= sizeof line) {
            S4R_Log("OpenGL extensions: %s", line);
            length = 0;
        }
        if (name != 0 && name < sizeof line) {
            if (length != 0)
                line[length++] = ' ';
            memcpy(line + length, names, name);
            length += name;
            line[length] = '\0';
        }
        names += name;
        names += strspn(names, " ");
    }
    if (length != 0)
        S4R_Log("OpenGL extensions: %s", line);
}

} /* namespace */

bool SoftwareOnlyQuirk::Needed()
{
    const GlApi &gl = GlApi::Get();
    return gl.powerOfTwoTexturesOnly || gl.bindFramebuffer == nullptr || gl.blitFramebuffer == nullptr;
}

void SoftwareOnlyQuirk::Detect(HWND hwnd)
{
    Active() = GlContext::Instance().Use(hwnd) && Needed();
    if (Active()) {
        S4R_Log("OpenGL: the driver cannot run the hardware renderer, software rendering only");
        LogExtensions();
    }
}

void SoftwareOnlyQuirk::Apply(engine::SGfxRenderConfiguration &configuration)
{
    static bool asked = false;
    if (!asked && configuration.hwnd != nullptr) {
        asked = true;
        Detect(configuration.hwnd);
    }
    if (Active())
        configuration.Set(GraphicsFlags::LandscapeHardware, false); /* the objects too */
}

} // namespace engine::gfxengine::opengl::quirks
