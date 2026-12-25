/*
 * Frame.hpp - the stack slots of DrawObjects (0x18C11BB0) that more than one piece uses.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_FRAME_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_FRAME_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/GfxMapCell.hpp"
#include "engine/gfxengine/drawobjects/DelayedDraw.hpp"
#include "engine/gfxengine/drawobjects/ListDraw.hpp"
#include "engine/gfxengine/drawobjects/TopDraw.hpp"

namespace engine::gfxengine::drawobjects {

/* Each member names its stack slot [ebp-N]. A slot that only one piece uses is a local of that piece. The original
 * reuses slots: a piece that writes a member and reads it only itself may treat it as its own temporary, but writes it
 * back here when the value is still in the slot at the piece's exit and another piece reads the member.
 * GUESS: the names */
struct Frame {
    static constexpr int kColumns = 0x498, kDelayed = 256, kList = 0x200, kTop = 0x200;
    static constexpr uint8_t kNoDelayed = 0xFF;

    int32_t cellIndex;        /* -0x04: index of the current cell (also a general temporary) */
    int32_t screenY;          /* -0x0C: 16.16 */
    int32_t screenX;          /* -0x10: 16.16 */
    int32_t listCount;        /* -0x14 */
    int32_t row;              /* -0x18 */
    uint32_t deviceHeight;    /* -0x1C: out-parameter of the surface lock */
    uint32_t deviceWidth;     /* -0x20: out-parameter of the surface lock */
    int32_t m24;              /* -0x24 */
    int32_t rowCellIndex;     /* -0x28: index of the cell without the parity offset */
    int32_t cellX;            /* -0x2C: column + parity */
    int32_t viewHeight;       /* -0x30 */
    int32_t parity;           /* -0x34: row & 1 */
    int32_t stride;           /* -0x38: cells per row, 0x18C39008 */
    int32_t viewWidth;        /* -0x3C */
    int32_t halfViewWidth;    /* -0x40 */
    int32_t m44;              /* -0x44 */
    int32_t column;           /* -0x48 */
    int32_t m4C;              /* -0x4C */
    int32_t lastRow;          /* -0x50: the row loop ends before it */
    GfxMapCell *cell;         /* -0x54 */
    int32_t m58;              /* -0x58 */
    int32_t topCount;         /* -0x60 */
    uint8_t mark;             /* -0x64: index of the next delayed entry */
    int32_t m68;              /* -0x68: viewWidth >> 16, set by the row head */
    int32_t m70;              /* -0x70: the row's last column in the cell loop; an x offset in the extra list */
    int32_t heightOffset;     /* -0x74: -8 * viewHeight after the setup (also a temporary) */
    int32_t originY;          /* -0x7C */
    int32_t columnSpan;       /* -0x84 */
    int32_t originX;          /* -0x88 */
    int32_t rowSpan;          /* -0x90 */
    GfxMapCell *cells;        /* -0x94: 0x18C3900C */
    int32_t halfCellOffset;   /* -0x98: -(viewWidth / 2) */

    uint8_t columnMap[kColumns]; /* -0x498: per column the delayed entry to draw there, or kNoDelayed */
    ListDraw list[kList];        /* -0x3498 */
    DelayedDraw delayed[kDelayed]; /* -0x4498 */
    TopDraw top[kTop];           /* -0x6498 */
};

} /* namespace engine::gfxengine::drawobjects */

#endif
