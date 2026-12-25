/* DirectDrawBackend.cpp - see DirectDrawBackend.hpp. */
#include <windows.h>
#include <ddraw.h>
#include <string.h>
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw7.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"

namespace engine::gfxengine::opengl {

namespace {

uint32_t CC_STDCALL CreateSoft(void *, void **directDraw, void *)
{
    *directDraw = static_cast<IDirectDraw *>(new SoftDirectDraw());
    return DD_OK;
}

uint32_t CC_STDCALL CreateSoftEx(const void *, void **directDraw, const void *, void *)
{
    *directDraw = static_cast<IDirectDraw7 *>(new SoftDirectDraw7());
    return DD_OK;
}

} /* namespace */

bool DirectDrawBackend::Enabled()
{
    static int enabled = -1;
    if (enabled < 0) {
        char value[8];
        enabled = !(GetEnvironmentVariableA("S4REBUILD_OPENGL", value, sizeof value) != 0 && value[0] == '0');
    }
    return enabled != 0;
}

bool DirectDrawBackend::HardwareEnabled()
{
    static int enabled = -1;
    if (enabled < 0) {
        char value[8];
        enabled = GetEnvironmentVariableA("S4REBUILD_GLHW", value, sizeof value) != 0 && value[0] == '1';
    }
    return enabled != 0 && Enabled();
}

DirectDrawBackend::CreateFn DirectDrawBackend::Create(CreateFn system)
{
    return Enabled() ? &CreateSoft : system;
}

DirectDrawBackend::CreateExFn DirectDrawBackend::CreateEx(CreateExFn system)
{
    return Enabled() ? &CreateSoftEx : system;
}

DirectDrawBackend::Frame::Frame() { SoftDisplay::Instance().BeginFrame(); }
DirectDrawBackend::Frame::~Frame() { SoftDisplay::Instance().EndFrame(); }

} // namespace engine::gfxengine::opengl
