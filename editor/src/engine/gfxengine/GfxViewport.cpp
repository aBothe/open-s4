/*
 * GfxViewport.cpp - 0x18C0E910 of GfxEngine.dll: sets the viewport of the two renderers.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxViewport.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/opengl/hardware/TriangleRenderer.hpp"

namespace engine::gfxengine {

void CC_THISCALL GfxViewport::Set(GfxDevice *device, int32_t x, int32_t y, int32_t width, int32_t height)
{
    GfxDeviceFields *fields = GfxDeviceFields::Of(device);
    fields->viewport = {x, y, width, height};
    if (fields->landscapeRenderer == NULL)
        return;
    fields->landscapeRenderer->SetViewport(x, y, width, height);
    if (fields->objectRenderer != NULL)
        fields->objectRenderer->SetViewport(x, y, width, height);
}

} /* namespace engine::gfxengine */
