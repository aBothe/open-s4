/* TexturePageLoader.cpp - see TexturePageLoader.hpp */
#include "s4.h"
#include "engine/gfxengine/TexturePageLoader.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include <string.h>

namespace engine::gfxengine {

/* 0x18C0F520 (cdecl, 4 arguments): see TexturePageLoader.hpp. The original's eax at the ret is the bool in al. */
bool TexturePageLoader::CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide)
{
    if (hardware == 0) {
        /* software: the page (0x10000 bytes) and its palette (0x300 bytes, after the page in the source) */
        uint8_t *const table = reinterpret_cast<uint8_t *>(uintptr_t(GAME_VAR(uint32_t, 0x18CA11E4)));
        memcpy(table + (index << 16), source, 0x10000);
        uint8_t *const palette = reinterpret_cast<uint8_t *>(uintptr_t(0x18C983E4)) + index * 0x300;
        memcpy(palette, static_cast<const uint8_t *>(source) + 0x10000, 0x300);
        return true;
    }

    /* hardware: lock the page's surface (slot 0x1C: pitch, bits; flags 0), copy into the bits, unlock (slot 0x20) */
    void *const page = GfxDeviceFields::Of(GfxDevice::Current())->landscapeTextures[index];
    void **const vtable = *reinterpret_cast<void ***>(page);
    uint32_t pitch = 0;
    void *bits = NULL;
    uint32_t hr = ((uint32_t(CC_THISCALL *)(void *, uint32_t *, void **, uint32_t))vtable[0x1C / 4])(page, &pitch, &bits,
                                                                                                  0);
    if (hr != 0) {
        GfxRuntime::ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C399E8)));
        return false;
    }

    /* the count of dwords: 0x8000 for the wide page, else 0x2000 */
    const uint32_t dwords = wide != 0 ? 0x8000u : 0x2000u;
    memcpy(bits, source, dwords * 4);

    hr = ((uint32_t(CC_THISCALL *)(void *))vtable[0x20 / 4])(page);
    if (hr != 0) {
        GfxRuntime::ReportError(hr, reinterpret_cast<const char *>(uintptr_t(0x18C399C4)));
        return false;
    }
    return true;
}

bool CC_CDECL S4R_TexturePageLoader_CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide)
{
    return TexturePageLoader::CopyPage(index, source, hardware, wide);
}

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
