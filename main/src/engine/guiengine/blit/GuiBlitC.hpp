/* GuiBlitC.hpp - the four word fill and dither routines of GuiEngine2.dll (image base 0x18800000).
 * All four are cdecl, return void and preserve every register (pushal/popal in the original). The original keeps their arguments and running
 * values in scratch globals; here they are parameters and locals (nothing else reads them). Names marked (guess) are not confirmed. */
#ifndef S4R_GUI_GUIBLITC_HPP
#define S4R_GUI_GUIBLITC_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine::blit {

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
     * pixels alternating colourA / colourB (low word), and the two colours swap on every row (the original keeps the swap in globals).
     * The original also computes a parity word (esi) that never reaches a store; it is not ported (the stores do not depend on it). */
    static void FillCheckeredRows(int32_t base, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t rows,
                                  int32_t colourA, int32_t colourB);
};

} /* namespace engine::guiengine::blit */

#endif
