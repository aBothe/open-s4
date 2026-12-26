/* SoftwareOnlyQuirk.cpp - see SoftwareOnlyQuirk.hpp. */
#include "engine/gfxengine/opengl/quirks/SoftwareOnlyQuirk.hpp"
#include "engine/gfxengine/opengl/GlApi.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"

/* dllmain.cpp (declared in s4.h, which does not go with GL/gl.h) */
void S4R_Log(const char *fmt, ...);

namespace engine::gfxengine::opengl::quirks {

bool SoftwareOnlyQuirk::Needed()
{
    const GlApi &gl = GlApi::Get();
    return gl.powerOfTwoTexturesOnly || gl.bindFramebuffer == nullptr || gl.blitFramebuffer == nullptr;
}

bool SoftwareOnlyQuirk::Detect(HWND hwnd)
{
    Active() = GlContext::Instance().Use(hwnd) && Needed();
    if (Active())
        S4R_Log("OpenGL: the driver cannot run the hardware renderer, software rendering only");
    return Active();
}

void SoftwareOnlyQuirk::Apply(engine::SGfxRenderConfiguration &configuration)
{
    if (Active())
        configuration.Set(GraphicsFlags::LandscapeHardware, false); /* the objects too */
}

} // namespace engine::gfxengine::opengl::quirks
