/*
 * ViewFrame.hpp - the locals of the landscape draw function (0x18C230F0) that the code after the view setup
 * reads. The comments give the original's stack slot (esp+N after the prologue, before its pushes).
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_VIEWFRAME_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_VIEWFRAME_HPP

#include <stdint.h>

namespace engine::gfxengine::landscape {

struct ViewFrame {
    int32_t scaleX;      /* esp+0xE4: ((H << 14) + W) << 2) / W, the x step of the view (H = clip height - view y) */
    int32_t offsetX;     /* esp+0xA0: the viewport x offset (0x18C38FFC) */
    int32_t offsetY;     /* esp+0x38: the negated y offset ((view y << 16) + offsetX, negated) */
    int32_t width;       /* esp+0xC0: the viewport width (0x18C38FF8) */
    int32_t rowsEnd;     /* esp+0xD0: the row index after the last drawn row */
    int32_t colStart;    /* esp+0xDC: the negated half width minus the column argument */
    int32_t rowStart;    /* esp+0x50: half width minus the column argument */
    int32_t dst[4];      /* esp+0x54..0x60: the destination rectangle (left, top, right, bottom) of the self-blit */
    int32_t src[4];      /* esp+0xA8..0xB4: the source rectangle of the self-blit */
    uint8_t flag2f;      /* esp+0x2F: the first-column flag the body's tile tests read (0x18C2345C..0x18C2347E) */
};

} // namespace engine::gfxengine::landscape

#endif
