/*
 * BlitScratch.hpp - the working variables of the fill loops of DrawObjects, GfxEngine.dll 0x18CB7DF8..0x18CB7E4C (zero at
 * start). The field names are GUESSES from their uses in Fill.cpp and Lists.cpp. The inline asm of Lists.cpp addresses the
 * fields by offset from the symbol, so the layout is fixed.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_BLITSCRATCH_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_BLITSCRATCH_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::gfxengine::drawobjects {

struct BlitScratch {
    uint32_t palette;             /* +0x00: the colour table of the piece */
    uint32_t stream;              /* +0x04: the packed pixel stream */
    int32_t  cols;                /* +0x08: source width */
    int32_t  rows;                /* +0x0C: source height (written, never read) */
    int32_t  width;               /* +0x10: width on the screen */
    int32_t  height;              /* +0x14: height on the screen */
    int32_t  yLimit;              /* +0x18: set to 0 and compared with */
    int32_t  y;                   /* +0x1C: the screen row */
    int32_t  surfaceMin;          /* +0x20: first byte of the surface */
    int32_t  surfaceMax;          /* +0x24: behind-last byte of the surface */
    int32_t  x;                   /* +0x28: the screen column */
    int32_t  step;                /* +0x2C: 16.16 step of the zoom */
    uint32_t rowStart;            /* +0x30: surface address of the current row */
    uint32_t rowStream;           /* +0x34: stream position at the start of the row */
    uint32_t rowRepeat;           /* +0x38: counter of the repeated rows */
    uint32_t rowColumns;          /* +0x3C: columns left of the row */
    uint32_t fractionY;           /* +0x40: 16.16 row fraction */
    uint32_t fractionX;           /* +0x44: 16.16 column fraction */
    uint32_t lineStart;           /* +0x48: left edge of the line (clipped draw) */
    uint32_t clipLeft;            /* +0x4C: left clip address of the row */
    uint32_t clipRight;           /* +0x50: right clip address of the row */
};
static_assert(sizeof(BlitScratch) == 0x54 && offsetof(BlitScratch, clipRight) == 0x50, "BlitScratch layout");

} // namespace engine::gfxengine::drawobjects

/* one instance, with a C symbol for the inline asm (defined in Fill.cpp) */
extern "C" engine::gfxengine::drawobjects::BlitScratch S4R_blitScratch;

#endif
