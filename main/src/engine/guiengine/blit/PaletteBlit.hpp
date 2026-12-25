/* PaletteBlit.hpp - the palette blitter of GuiEngine2 (0x18802150, cdecl, 11 stack arguments). */
#ifndef S4R_GUI_PALETTEBLIT_HPP
#define S4R_GUI_PALETTEBLIT_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine::blit {

struct PaletteBlit {
    /* 0x18802150: copies `height` rows (at least one) of `width` pixels. Source and destination are byte addresses:
     * the source starts at srcBase + srcRow * srcStride + srcX, the destination at dstBase + dstRow * dstStride + dstX * 2.
     * Every source byte is a palette index; the 16-bit palette entry is stored as one word of the destination. */
    static void CopyRows(int32_t srcBase, int32_t srcStride, int32_t srcX, int32_t srcRow, int32_t width, int32_t height,
                         int32_t dstBase, int32_t dstStride, int32_t dstX, int32_t dstRow, int32_t palette);
};

} /* namespace engine::guiengine::blit */

#endif
