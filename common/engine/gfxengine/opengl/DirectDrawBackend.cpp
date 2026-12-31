/* DirectDrawBackend.cpp - see DirectDrawBackend.hpp. */
#include <windows.h>
#include <ddraw.h>
#include <string.h>
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw7.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"

namespace engine::gfxengine::opengl {

uint32_t CC_STDCALL DirectDrawBackend::Create(void *, void **directDraw, void *)
{
    *directDraw = static_cast<IDirectDraw *>(new SoftDirectDraw());
    return DD_OK;
}

uint32_t CC_STDCALL DirectDrawBackend::CreateEx(const void *, void **directDraw, const void *, void *)
{
    *directDraw = static_cast<IDirectDraw7 *>(new SoftDirectDraw7());
    return DD_OK;
}

DirectDrawBackend::Frame::Frame() { SoftDisplay::Instance().BeginFrame(); }
DirectDrawBackend::Frame::~Frame() { SoftDisplay::Instance().EndFrame(); }

} // namespace engine::gfxengine::opengl
