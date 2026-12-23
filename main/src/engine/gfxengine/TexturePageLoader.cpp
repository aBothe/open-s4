/* TexturePageLoader.cpp - see TexturePageLoader.hpp */
#include "s4.h"
#include "engine/gfxengine/TexturePageLoader.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"

namespace engine::gfxengine {

/* 0x18C0F780 */
bool TexturePageLoader::Run()
{
    GFX_TRACE("GFX ENGINE: Read in all texture pages...");
    /* the software mode sets flag719 (before the null check, as the original) */
    if (LandscapeHwBit() == 0)
        GfxDevice::Current()->flag719 = 1;
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL)
        return true;

    /* 0x18C0FB50 (cdecl, 4 arguments): loads the texture set through the reload callback */
    typedef bool(CC_CDECL *LoadTextureSetFn)(uint8_t hardware, uint8_t flag719, uint8_t mode555, int32_t count);
    if (!((LoadTextureSetFn)0x18C0FB50)(static_cast<uint8_t>(LandscapeHwBit()), device->flag719,
                                        DeviceQueries::ColourClass() == 1 ? 1 : 0, 0x2C)) {
        ((GfxTraceFn)IAT_PTR(0x18C31000))(0, "GFX ENGINE: Error while loading texture set!");
        return false;
    }

    if (LandscapeHwBit() == 0) {
        GFX_TRACE("GFX ENGINE: Begin set up luminance tables.");
        /* 0x18C2E88A (cdecl: palette, table): builds 0x800 bytes of luminance table from the 0x300 bytes of the
         * page's palette (filled by 0x18C0F520) */
        typedef void(CC_CDECL *LuminanceFn)(const void *palette, uint32_t table);
        for (int i = 0; i < 44; i++) {
            ((LuminanceFn)0x18C2E88A)(reinterpret_cast<const void *>(static_cast<uintptr_t>(0x18C983E4 + 0x300 * i)),
                                      GAME_VAR(uint32_t, 0x18CA11EC) + 0x800 * i);
        }
        GFX_TRACE("GFX ENGINE: End set up luminance tables.");
    }
    return true;
}

} // namespace engine::gfxengine
