/* GuiBlitC.hpp - the four word fill and dither routines of GuiEngine2.dll (image base 0x18800000).
 * All four are cdecl, return void and preserve every register (pushal/popal in the original). Their scratch globals are
 * written exactly as the original does; the accessors below name them. Names marked (guess) are not confirmed. */
#ifndef S4R_GUI_GUIBLITC_HPP
#define S4R_GUI_GUIBLITC_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

class GuiBlitC {
public:
    /* 0x18802030, cdecl, 6 args: writes one 16-bit colour into the pixels x0 .. xEnd (inclusive, at least one pixel) of one row.
     * base: byte address of the surface; pitch: row stride in bytes; x0, xEnd: pixel columns; row: row index; colour: low word. */
    static void FillRowSpan(int32_t base, int32_t pitch, int32_t x0, int32_t row, int32_t xEnd, int32_t colour);

    /* 0x188020C0, cdecl, 6 args: writes one 16-bit colour into column x of the rows rowStart .. rowEnd (at least one row).
     * base: byte address of the surface; pitch: row stride in bytes; x: pixel column; colour: low word. */
    static void FillColumnSpan(int32_t base, int32_t pitch, int32_t x, int32_t rowStart, int32_t rowEnd, int32_t colour);

    /* 0x188023D0, cdecl, 7 args: a checkerboard (dithered) fill of one colour. Every row writes the even pixels of the span
     * (relative to its start), and the start moves by one pixel on every other row. The start is
     * base + 2 * (x + (pitch / 2) * y) (pitch / 2 is a signed shift). Rows (at least one) advance by pitch bytes.
     * width: pixels per row; colour: low word. */
    static void FillDitheredRows(int32_t base, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t rows, int32_t colour);

    /* 0x18802510, cdecl, 8 args: a two-colour checkerboard. Same start address as FillDitheredRows. Each row draws width - 1
     * pixels alternating colourA / colourB (low word), and the two colours swap on every row (the swap is kept in globals).
     * The original also computes a parity word (esi) that never reaches a store; it is not ported (the stores do not depend on it). */
    static void FillCheckeredRows(int32_t base, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t rows,
                                  int32_t colourA, int32_t colourB);

private:
    /* FillRowSpan: scratch globals of 0x18802030 */
    static int32_t &RowFillBase() { return GAME_VAR(int32_t, 0x1880B5D0); }
    static int32_t &RowFillPitch() { return GAME_VAR(int32_t, 0x1880B5E8); }
    static int32_t &RowFillX0() { return GAME_VAR(int32_t, 0x1880B70C); }
    static int32_t &RowFillRow() { return GAME_VAR(int32_t, 0x1880B5B8); }
    static int32_t &RowFillXEnd() { return GAME_VAR(int32_t, 0x1880B620); }
    static uint16_t &RowFillColour() { return GAME_VAR(uint16_t, 0x1880B6C8); }

    /* FillColumnSpan: scratch globals of 0x188020C0 */
    static int32_t &ColFillBase() { return GAME_VAR(int32_t, 0x1880B7A4); }
    static int32_t &ColFillPitch() { return GAME_VAR(int32_t, 0x1880B624); }
    static int32_t &ColFillX() { return GAME_VAR(int32_t, 0x1880B588); }
    static int32_t &ColFillRowStart() { return GAME_VAR(int32_t, 0x1880B6DC); }
    static int32_t &ColFillRowEnd() { return GAME_VAR(int32_t, 0x1880B73C); }
    static uint16_t &ColFillColour() { return GAME_VAR(uint16_t, 0x1880B5EC); }

    /* FillDitheredRows: scratch globals of 0x188023D0 */
    static int32_t &DitherColour() { return GAME_VAR(int32_t, 0x1880B640); }
    static int32_t &DitherWidth() { return GAME_VAR(int32_t, 0x1880B5E4); }
    static int32_t &DitherRows() { return GAME_VAR(int32_t, 0x1880B71C); }
    static int32_t &DitherPitch() { return GAME_VAR(int32_t, 0x1880B6F4); }
    static int32_t &DitherY() { return GAME_VAR(int32_t, 0x1880B638); }
    static int32_t &DitherX() { return GAME_VAR(int32_t, 0x1880B5C4); }
    static int32_t &DitherStart() { return GAME_VAR(int32_t, 0x1880B708); }
    static int32_t &DitherRowPtr() { return GAME_VAR(int32_t, 0x1880B598); }

    /* FillCheckeredRows: scratch globals of 0x18802510 */
    static int32_t &CheckerArgA() { return GAME_VAR(int32_t, 0x1880B59C); }      /* the 7th argument (arg6) */
    static int32_t &CheckerArgB() { return GAME_VAR(int32_t, 0x1880B644); }      /* the 8th argument (arg7) */
    static int32_t &CheckerWidth() { return GAME_VAR(int32_t, 0x1880B710); }
    static int32_t &CheckerRows() { return GAME_VAR(int32_t, 0x1880B720); }
    static int32_t &CheckerX() { return GAME_VAR(int32_t, 0x1880B6E8); }
    static int32_t &CheckerY() { return GAME_VAR(int32_t, 0x1880B6AC); }
    static int32_t &CheckerPitch() { return GAME_VAR(int32_t, 0x1880B6CC); }
    static int32_t &CheckerStart() { return GAME_VAR(int32_t, 0x1880B6C0); }
    static int32_t &CheckerRowPtr() { return GAME_VAR(int32_t, 0x1880B6D4); }
    /* the two colour slots: each row reads them, writes the even pixels from slot A and the odd pixels from slot B, and stores
     * them back swapped, so the colours alternate from row to row */
    static int32_t &CheckerSlotA() { return GAME_VAR(int32_t, 0x1880B63C); }
    static int32_t &CheckerSlotB() { return GAME_VAR(int32_t, 0x1880B6FC); }
};

} /* namespace engine::guiengine */

#endif
