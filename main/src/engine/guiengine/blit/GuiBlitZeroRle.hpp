/* GuiBlitZeroRle.hpp - the 16-bit RLE decoder of GuiEngine2.dll with zero runs (0x18801260, cdecl, six stack arguments, the caller
 * pops them). The name is a guess: it has the same shape as GuiBlitA::RlePalette (0x18801670), but its control byte 0 writes zero
 * pixels where RlePalette skips them, and control byte 1 writes zero pixels that do not wrap to the next row. The original returns
 * eax = the stride argument (the last value loaded before its pushal/popal); no caller in this rebuild reads it, and nothing in the
 * DLL calls 0x18801260 directly. */
#ifndef S4R_GUI_GUIBLITZERORLE_HPP
#define S4R_GUI_GUIBLITZERORLE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine::blit {

class GuiBlitZeroRle {
public:
    /* 0x18801260 (cdecl, 6 arguments, ret 0): decodes the stream `src` into the 16-bit rows at `dst`, `stride` bytes apart, `width`
     * pixels per row. Control bytes: above 1 = one pixel palette[control]; 0 = a count byte n, then n zero pixels (a run that passes
     * the row end continues at the start of the next row); 1 = a count byte n, then n zero pixels in the row (no wrap), and a count
     * of 0 ends the decoding after the rest of the row is zeroed. arg5 is stored by the original and never read (a guess: a height). */
    static void CC_CDECL Decode(int32_t palette, const uint8_t *src, uint16_t *dst, int32_t stride, int32_t width, int32_t arg5);
};

} /* namespace engine::guiengine::blit */

#endif
