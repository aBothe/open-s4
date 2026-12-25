/* TexturePageLoader.cpp - see TexturePageLoader.hpp */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/TexturePageLoader.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/GfxPixelState.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include <string.h>

namespace engine::gfxengine {

/* 0x18C0F520 (cdecl, 4 arguments): see TexturePageLoader.hpp. The original's eax at the ret is the bool in al. */
bool TexturePageLoader::CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide)
{
    if (hardware == 0) {
        /* software: the page (0x10000 bytes) and its palette (0x300 bytes, after the page in the source) */
        uint8_t *const table = reinterpret_cast<uint8_t *>(uintptr_t(GfxDrawBuffers::Unknown11E4Word()));
        memcpy(table + (index << 16), source, 0x10000);
        uint8_t *const palette = reinterpret_cast<uint8_t *>(uintptr_t(GFX_ADDR(S4R_texturePalettes))) + index * 0x300;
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
        GfxRuntime::ReportError(hr, "LockTextureSurfaceForContentLoad");
        return false;
    }

    /* the count of dwords: 0x8000 for the wide page, else 0x2000 */
    const uint32_t dwords = wide != 0 ? 0x8000u : 0x2000u;
    memcpy(bits, source, dwords * 4);

    hr = ((uint32_t(CC_THISCALL *)(void *))vtable[0x20 / 4])(page);
    if (hr != 0) {
        GfxRuntime::ReportError(hr, "UnlockTextureSurfaceForContentLoad");
        return false;
    }
    return true;
}

bool CC_CDECL S4R_TexturePageLoader_CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide)
{
    return TexturePageLoader::CopyPage(index, source, hardware, wide);
}

/* 0x18C0FB50 (rebuilt): cdecl, four stack arguments. A record of the reload callback's list: the word of flags at +0,
 * a byte at +3 (compared with count), the dword size at +4, the data at +8; the next record is at +size+8.
 * The original keeps the record in eax and the arguments on the stack. Its result is al: 1 on success, 0 on failure.
 * (The flag lives in the arg3 slot: the original's final read is after its push of edi, which moves it there.)
 * The reload callback takes bools: the rebuilt call passes flag719 and mode555 as 0 or 1, the original passes the
 * zero-extended bytes (a bool reads only the low byte). */
bool TexturePageLoader::LoadTextureSet(uint8_t hardware, uint8_t flag719, uint8_t mode555, int32_t count)
{
    GfxReloadProc reload = EngineCallbacks::Reload();
    if (reload == NULL)
        return false;
    uint8_t *rec = static_cast<uint8_t *>(reload(1, flag719 != 0, mode555 != 0));
    if (rec == NULL)
        return false;
    if (static_cast<uint32_t>(rec[3]) != static_cast<uint32_t>(count))
        return false;

    const bool wantHardware = hardware != 0;
    uint32_t size = *reinterpret_cast<uint32_t *>(rec + 4);
    if (size != 0) {
        /* walk the records while the flag bit 0x2 of the record is the same as the hardware flag */
        do {
            const bool bitSet = (*reinterpret_cast<uint16_t *>(rec) & 0x2) != 0;
            if (bitSet != wantHardware)
                break;
            rec += size + 8;
            size = *reinterpret_cast<uint32_t *>(rec + 4);
        } while (size != 0);
    }
    if (size == 0) {
        /* the record has no data: it is used only when the flag bit and the hardware flag differ */
        const bool bitSet = (*reinterpret_cast<uint16_t *>(rec) & 0x2) != 0;
        if (bitSet == wantHardware)
            return false;
    }

    uint8_t *source = rec + 8;
    bool ok = true;
    if (!wantHardware) {
        /* software: 0x10300 bytes per page (the page and its palette) */
        for (int32_t i = 0; i < count; i++) {
            if (!CopyPage(static_cast<uint32_t>(i), source, 0, 1)) {
                ok = false;
                break;
            }
            source += 0x10300;
        }
    } else if (flag719 == 0) {
        /* hardware, narrow pages: 0x2000 dwords each */
        for (int32_t i = 0; i < count; i++) {
            if (!CopyPage(static_cast<uint32_t>(i), source, 1, 0)) {
                ok = false;
                break;
            }
            source += 0x8000;
        }
    } else {
        /* hardware, wide pages: 0x8000 dwords each */
        for (int32_t i = 0; i < count; i++) {
            if (!CopyPage(static_cast<uint32_t>(i), source, 1, flag719)) {
                ok = false;
                break;
            }
            source += 0x20000;
        }
    }

    /* the final call of the callback: (0, true, mode == 1); the original reads the callback pointer again */
    const uint32_t mode = GfxPixelState::ColourClass();
    EngineCallbacks::Reload()(0, true, mode == 1);
    return ok;
}

/* 0x18C2E88A (rebuilt): cdecl, two stack arguments. See TexturePageLoader.hpp. The MMX loop (0x18C2FDEC) runs 256 times;
 * each step reads three bytes and writes four words. The shift by 7 cannot carry from one word into the next, since
 * every source byte is below 256. The wrapper keeps every register, so the rebuilt version does not change any. */
void TexturePageLoader::WidenPalette(const uint8_t *rgb, uint16_t *dst)
{
    for (uint32_t i = 0; i < 0x100; i++) {
        const uint32_t b0 = rgb[0];
        const uint32_t b1 = rgb[1];
        const uint32_t b2 = rgb[2];
        dst[0] = static_cast<uint16_t>(b2 << 7);
        dst[1] = static_cast<uint16_t>(b1 << 7);
        dst[2] = static_cast<uint16_t>(b0 << 7);
        dst[3] = 0;
        rgb += 3;
        dst += 4;
    }
}

/* 0x18C0F780 */
bool TexturePageLoader::Run()
{
    GFX_TRACE("GFX ENGINE: Read in all texture pages...");
    /* the software mode sets flag719 (before the null check, as the original) */
    if (!LandscapeHwBit())
        GfxDevice::Current()->flag719 = 1;
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL)
        return true;

    /* 0x18C0FB50 (cdecl, 4 arguments): loads the texture set through the reload callback */
    typedef bool(CC_CDECL *LoadTextureSetFn)(uint8_t hardware, uint8_t flag719, uint8_t mode555, int32_t count);
    if (!((LoadTextureSetFn)0x18C0FB50)(static_cast<uint8_t>(LandscapeHwBit()), device->flag719,
                                        DeviceQueries::ColourClass() == 1 ? 1 : 0, 0x2C)) {
        engine::gfxengine::GfxImports::trace(0, "GFX ENGINE: Error while loading texture set!");
        return false;
    }

    if (!LandscapeHwBit()) {
        GFX_TRACE("GFX ENGINE: Begin set up luminance tables.");
        /* 0x18C2E88A (cdecl: palette, table): builds 0x800 bytes of luminance table from the 0x300 bytes of the
         * page's palette (filled by 0x18C0F520) */
        typedef void(CC_CDECL *LuminanceFn)(const void *palette, uint32_t table);
        for (int i = 0; i < 44; i++) {
            ((LuminanceFn)0x18C2E88A)(reinterpret_cast<const void *>(static_cast<uintptr_t>(GFX_ADDR(S4R_texturePalettes) + 0x300 * i)),
                                      GfxDrawBuffers::LuminanceTables() + 0x800 * i);
        }
        GFX_TRACE("GFX ENGINE: End set up luminance tables.");
    }
    return true;
}

} // namespace engine::gfxengine
