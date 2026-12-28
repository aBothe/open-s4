/* GuiBlitCopy.hpp - the rectangle copy of 16-bit pixels of GuiEngine2.dll (0x188010B0, cdecl, ten stack arguments, the caller
 * pops them). The name is a guess from the listing: the routine copies words as they are (no palette lookup; the palette copy is
 * PaletteBlit::CopyRows at 0x18802150). Nothing in the DLL calls 0x188010B0 directly. The original returns eax = the dstRow
 * argument (the last value loaded before its pushal/popal); no caller in this rebuild reads it. */
#ifndef S4R_GUI_GUIBLITCOPY_HPP
#define S4R_GUI_GUIBLITCOPY_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine::blit {

class GuiBlitCopy {
public:
    /* 0x188010B0 (cdecl, 10 arguments, ret 0): copies `height` rows (at least one) of `width` pixels (16-bit words). The source
     * starts at srcBase + srcRow * srcStride + 2 * srcX, the destination at dstBase + dstRow * dstStride + 2 * dstX. Rows are
     * copied in 16-, 8- and 1-word blocks; the 8-byte blocks read both dwords before writing them, as the listing does, so
     * overlapping source and destination give the same bytes as the original. */
    static void CC_CDECL CopyWordRows(int32_t srcBase, int32_t srcStride, int32_t srcX, int32_t srcRow, int32_t width,
                                      int32_t height, int32_t dstBase, int32_t dstStride, int32_t dstX, int32_t dstRow);
};

} /* namespace engine::guiengine::blit */

#endif
