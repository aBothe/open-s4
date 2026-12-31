/* RenderDeviceCreation.cpp - see RenderDeviceCreation.hpp (the SEH frame of the original is not reproduced) */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RenderDeviceCreation.hpp"
#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

/* 0x18C0F350 */
bool RenderDeviceCreation::Run()
{
    if (GfxDevice::Current() != NULL) {
        GFX_TRACE("GFX ENGINE: Engine is already initialized!");
        return false;
    }
    void *raw = GfxNew(sizeof(GfxDevice));
    GfxDevice::Current() = raw ? static_cast<GfxDevice *>(DeviceCtor(raw)) : NULL;
    if (GfxDevice::Current() == NULL)
        GFX_TRACE("GFX ENGINE: GFX ENGINE: Couldn't create gfx engine interface object!");
    return GfxDevice::Current() != NULL;
}

} // namespace engine::gfxengine
