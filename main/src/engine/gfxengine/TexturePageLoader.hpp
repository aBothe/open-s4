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
};

/* hook entry of CopyPage (cdecl, 4 arguments) */
bool CC_CDECL S4R_TexturePageLoader_CopyPage(uint32_t index, const void *source, uint8_t hardware, uint8_t wide);

} // namespace engine::gfxengine

#endif
