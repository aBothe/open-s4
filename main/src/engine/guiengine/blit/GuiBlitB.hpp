/* GuiBlitB.hpp - the three blit routines of GuiEngine2 (0x18801BD0, 0x18801DA0, 0x18801F70). All three take their
 * arguments on the stack (cdecl, the caller pops them). The two grey blitters are naked, transcribed from the listing, and
 * keep their scratch values in the variables defined in GuiBlitB.cpp; FrameRect16 is C++. */
#ifndef S4R_GUI_GUIBLITB_HPP
#define S4R_GUI_GUIBLITB_HPP

#include <stdint.h>

namespace engine::guiengine::blit {

class GuiBlitB {
public:
    /* 0x18801BD0 (cdecl, ret): decodes the RLE grey stream `stream` into the 555 rows at `dst`, `dstStride` bytes apart, using
     * the palette `palette`. `spare` is stored and never read. The signed/unsigned compares and the zero run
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
};

} /* namespace engine::guiengine::blit */

#endif
