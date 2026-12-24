/* PaletteBlit.cpp - CopyRows (0x18802150) of GuiEngine2, verified against the listing.
 *
 * Original (the arguments are stored in globals first, in stack order; the scratch pointers and the height are globals too):
 *   0x18802150: push ebp / mov ebp,esp / copies arg0..arg10 to 0x1880B5C0, B6E0, B570, B7A8, B5CC, B584, B738, B614, B6C4,
 *   B72C, B60C / pushal / esi = arg0 + arg3*arg1 + arg2 / edi = arg6 + arg9*arg7 + arg8*2 / ebp = palette (arg10) /
 *   row loop at 0x18802204: the width ebx is split into 16-pixel, 8-pixel and single-pixel groups; each pixel reads the
 *   source byte and writes pal[byte] as a word (dword groups of two words: low word first).
 *   Row end 0x1880238C: esi += arg1, edi += arg7, height--, loop while height > 0 (signed, so the first row always runs).
 */
#include "engine/guiengine/PaletteBlit.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"

namespace engine::guiengine {

void PaletteBlit::CopyRows(int32_t srcBase, int32_t srcStride, int32_t srcX, int32_t srcRow, int32_t width, int32_t height,
                           int32_t dstBase, int32_t dstStride, int32_t dstX, int32_t dstRow, int32_t palette)
{
    PaletteBlitArg(0) = srcBase;
    PaletteBlitArg(1) = srcStride;
    PaletteBlitArg(2) = srcX;
    PaletteBlitArg(3) = srcRow;
    PaletteBlitArg(4) = width;
    PaletteBlitArg(5) = height;
    PaletteBlitArg(6) = dstBase;
    PaletteBlitArg(7) = dstStride;
    PaletteBlitArg(8) = dstX;
    PaletteBlitArg(9) = dstRow;
    PaletteBlitArg(10) = palette;

    const uint16_t *pal = reinterpret_cast<const uint16_t *>(uintptr_t(palette));
    /* esi: source (byte offset arg3 * arg1 + arg2 from arg0); edi: destination (word offset arg8 from arg6 + arg9 * arg7) */
    uint8_t *src = reinterpret_cast<uint8_t *>(uintptr_t(srcBase + srcRow * srcStride + srcX));
    uint8_t *dst = reinterpret_cast<uint8_t *>(uintptr_t(dstBase + dstRow * dstStride + dstX * 2));
    PaletteBlitSrcPtr() = static_cast<int32_t>(uintptr_t(src));
    PaletteBlitDstPtr() = static_cast<int32_t>(uintptr_t(dst));
    int32_t rowsLeft = height;
    do {
        uint16_t *out = reinterpret_cast<uint16_t *>(dst);
        /* the 16, 8 and 1 pixel groups of the listing write the words in order: out[i] = pal[src[i]] */
        for (int32_t i = 0; i < width; ++i)
            out[i] = pal[src[i]];
        /* row end (0x1880238C): both running pointers advance by their strides and are stored before the height test */
        src += srcStride;
        dst += dstStride;
        PaletteBlitSrcPtr() = static_cast<int32_t>(uintptr_t(src));
        PaletteBlitDstPtr() = static_cast<int32_t>(uintptr_t(dst));
        --rowsLeft;
        PaletteBlitArg(5) = rowsLeft;
    } while (rowsLeft > 0);
}

} /* namespace engine::guiengine */
