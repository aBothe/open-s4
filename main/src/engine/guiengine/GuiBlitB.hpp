/* GuiBlitB.hpp - the three blit routines of GuiEngine2 (0x18801BD0, 0x18801DA0, 0x18801F70). All three are naked and
 * transcribed from the listing (GuiBlitB.cpp): they take their arguments on the stack (cdecl, the caller pops them) and
 * keep their scratch values in the DLL globals below, which the asm reads at the same absolute addresses. */
#ifndef S4R_GUI_GUIBLITB_HPP
#define S4R_GUI_GUIBLITB_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

class GuiBlitB {
public:
    /* 0x18801BD0 (cdecl, ret): decodes the RLE grey stream `stream` into the 555 rows at `dst`, `dstStride` bytes apart, using
     * the palette `palette`. `spare` is stored to 0x1880B5A4 and never read. The signed/unsigned compares and the zero run
     * that is not clipped at the row end are those of the original. */
    static void BlitRle555Grey(const uint16_t *palette, const uint8_t *stream, uint16_t *dst, int32_t dstStride,
                               int32_t width, int32_t spare);
    /* 0x18801DA0 (cdecl, ret): the 565 twin of BlitRle555Grey (the grey shift is 11 and 6, the factor 0x841). */
    static void BlitRle565Grey(const uint16_t *palette, const uint8_t *stream, uint16_t *dst, int32_t dstStride,
                               int32_t width, int32_t spare);
    /* 0x18801F70 (cdecl, ret): the outline of the rectangle x0..xEnd, y0..y1 (inclusive) in 16-bit pixels at `dstBase`
     * (pixel x is 2 * x bytes, rows are `stride` bytes apart). Row y0 is filled, the sides of the rows between are set,
     * row y1 is filled from x0 + 1. */
    static void FrameRect16(uint8_t *dstBase, int32_t stride, int32_t x0, int32_t y0, int32_t xEnd, int32_t y1,
                            uint16_t colour);

    /* the scratch globals of the three routines (the asm uses the same addresses) */
    /* [0x1880B578] palette, [0x1880B574] dst, [0x1880B5A8] stream, [0x1880B7B0] dst stride, [0x1880B6E4] width,
     * [0x1880B5A4] spare (stored only) of BlitRle555Grey */
    static int32_t &Rle555Palette() { return GAME_VAR(int32_t, 0x1880B578); }
    static int32_t &Rle555Dst() { return GAME_VAR(int32_t, 0x1880B574); }
    static int32_t &Rle555Stream() { return GAME_VAR(int32_t, 0x1880B5A8); }
    static int32_t &Rle555Stride() { return GAME_VAR(int32_t, 0x1880B7B0); }
    static int32_t &Rle555Width() { return GAME_VAR(int32_t, 0x1880B6E4); }
    static int32_t &Rle555Spare() { return GAME_VAR(int32_t, 0x1880B5A4); }
    /* [0x1880B730] palette, [0x1880B5FC] dst, [0x1880B608] stream, [0x1880B594] dst stride, [0x1880B6B8] width,
     * [0x1880B61C] spare (stored only) of BlitRle565Grey */
    static int32_t &Rle565Palette() { return GAME_VAR(int32_t, 0x1880B730); }
    static int32_t &Rle565Dst() { return GAME_VAR(int32_t, 0x1880B5FC); }
    static int32_t &Rle565Stream() { return GAME_VAR(int32_t, 0x1880B608); }
    static int32_t &Rle565Stride() { return GAME_VAR(int32_t, 0x1880B594); }
    static int32_t &Rle565Width() { return GAME_VAR(int32_t, 0x1880B6B8); }
    static int32_t &Rle565Spare() { return GAME_VAR(int32_t, 0x1880B61C); }
    /* [0x1880B628] base, [0x1880B718] stride, [0x1880B580] x0, [0x1880B6B4] y0, [0x1880B6F8] xEnd, [0x1880B5B0] y1,
     * [0x1880B6EC] colour (word) of FrameRect16 */
    static int32_t &FrameBase() { return GAME_VAR(int32_t, 0x1880B628); }
    static int32_t &FrameStride() { return GAME_VAR(int32_t, 0x1880B718); }
    static int32_t &FrameX0() { return GAME_VAR(int32_t, 0x1880B580); }
    static int32_t &FrameY0() { return GAME_VAR(int32_t, 0x1880B6B4); }
    static int32_t &FrameXEnd() { return GAME_VAR(int32_t, 0x1880B6F8); }
    static int32_t &FrameY1() { return GAME_VAR(int32_t, 0x1880B5B0); }
    static uint16_t &FrameColour() { return GAME_VAR(uint16_t, 0x1880B6EC); }
};

} /* namespace engine::guiengine */

#endif
