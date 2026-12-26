/*
 * TexturePageLoader.hpp - 0x18C0F780, "Read in all texture pages": the texture set, and in software mode the
 * luminance tables.
 */
#ifndef S4R_ENGINE_GFXENGINE_TEXTUREPAGELOADER_HPP
#define S4R_ENGINE_GFXENGINE_TEXTUREPAGELOADER_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class TexturePageLoader {
public:
    /* 0x18C0F780 (thiscall in the listing, ecx unused, no stack arguments, bool in al) */
    static bool Run();

    /* 0x18C0F520 (cdecl, 4 arguments, bool in al): copies one texture page. hardware == 0 (software): the 0x10000 bytes
     * of the page at 0x18CA11E4 + index << 16, and its 0x300-byte palette into 0x18C983E4 + index * 0x300. hardware != 0:
     * the page's surface (landscape texture slot index) is locked (slot 0x1C), 0x8000 dwords (wide != 0) or 0x2000 dwords
     * are copied into its bits, and it is unlocked (slot 0x20). A failing call is reported and the result is false. */
    static bool CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide);

    /* 0x18C0FB50 (cdecl, four arguments, the result in al): loads the texture set through the reload callback at
     * 0x18C665C0 and copies its pages with CopyPage. Returns true (1) on success, false (0) on failure. */
    static bool LoadTextureSet(uint8_t hardware, uint8_t highTextureQuality, uint8_t mode555, int32_t count);

    /* 0x18C2E88A (cdecl, two arguments: the source palette and the destination): widens 256 palette entries of three
     * bytes into four words each (b2 << 7, b1 << 7, b0 << 7, 0). The original's inner loop is MMX (0x18C2FDEC). */
    static void WidenPalette(const uint8_t *rgb, uint16_t *dst);
};

/* hook entry of CopyPage (cdecl, 4 arguments) */
bool CC_CDECL S4R_TexturePageLoader_CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide);

} // namespace engine::gfxengine

#endif
