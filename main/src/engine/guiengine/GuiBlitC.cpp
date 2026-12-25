/* GuiBlitC.cpp - the word fill and dither routines of GuiEngine2 (0x18802030, 0x188020C0, 0x188023D0, 0x18802510), verified
 * against the listing (gui.asm). Every function is cdecl and returns void. Each one stores its arguments in the scratch globals
 * first, as the original does, and all arithmetic is done on 32-bit addresses (uint32_t wraps like the original).
 *
 * 0x18802030 (FillRowSpan), 5 first bytes 55 8B EC 8B 45:
 *   arg0 -> 0x1880B5D0 (base), arg1 -> 0x1880B5E8 (pitch), arg2 -> 0x1880B70C (x0), arg3 -> 0x1880B5B8 (row),
 *   arg4 -> 0x1880B620 (xEnd), arg5 low word -> 0x1880B6C8 (colour).
 *   p = base + row * pitch + 2 * x0; end = p + 2 * (xEnd - x0); do { word[p] = colour; p += 2; } while (p <= end) (signed).
 *
 * 0x188020C0 (FillColumnSpan), 5 first bytes 55 8B EC 8B 45:
 *   arg0 -> 0x1880B7A4 (base), arg1 -> 0x1880B624 (pitch), arg2 -> 0x1880B588 (x), arg3 -> 0x1880B6DC (rowStart),
 *   arg4 -> 0x1880B73C (rowEnd), arg5 low word -> 0x1880B5EC (colour).
 *   p = base + rowStart * pitch + 2 * x; n = rowEnd - rowStart; do { word[p] = colour; p += pitch; } while (--n > 0) (signed).
 *
 * 0x188023D0 (FillDitheredRows), 5 first bytes 55 8B EC 8B 45:
 *   arg0 base, arg1 pitch -> 0x1880B6F4, arg2 x -> 0x1880B5C4, arg3 y -> 0x1880B638, arg4 width -> 0x1880B5E4,
 *   arg5 rows -> 0x1880B71C, arg6 colour -> 0x1880B640 (low word written).
 *   start = base + 2 * (x + (pitch / 2) * y) -> 0x1880B708 (pitch / 2 is the signed cdq/sub/sar sequence, i.e. truncating).
 *   The row parity: odd = (start & 2) != 0 for the first row, flipped on every row (the `not esi` at the row end).
 *   Row r: p = rowPtr (0x1880B598); count = width; if odd { p += 2; count -= 1 }; the pixels j = 0, 2, 4, ... with j < count are
 *   written (the 16-, 8- and 1-pixel groups of the listing all store the even pixels only). rowPtr += pitch after each row;
 *   rows executed = max(1, rows) (dec/jg).
 *
 * 0x18802510 (FillCheckeredRows), 5 first bytes 55 8B EC 8B 45:
 *   arg0 base, arg1 pitch -> 0x1880B6CC, arg2 x -> 0x1880B6E8, arg3 y -> 0x1880B6AC, arg4 width -> 0x1880B710,
 *   arg5 rows -> 0x1880B720, arg6 -> 0x1880B59C, arg7 -> 0x1880B644. start = base + 2 * (x + (pitch / 2) * y) -> 0x1880B6C0.
 *   Slots: 0x1880B6FC = colour for even pixels of the next row, 0x1880B63C = colour for odd pixels (both loaded from arg6 / arg7 in
 *   that order before the loop). Each row: w = width; ebx = width - 1; cx = slot 0x1880B63C, dx = slot 0x1880B6FC; then the two
 *   slots are stored swapped (0x1880B6FC = cx, 0x1880B63C = dx). Pixels j = 0 .. count-1 get cx when j is even and dx when odd.
 *   The row pointer (0x1880B6D4) advances by pitch; rows executed = max(1, rows).
 *   The original's esi parity flips every row but no store uses it: not ported. */
#include "engine/guiengine/GuiBlitC.hpp"

namespace engine::guiengine {

/* 0x18802030 */
void GuiBlitC::FillRowSpan(int32_t base, int32_t pitch, int32_t x0, int32_t row, int32_t xEnd, int32_t colour)
{
    RowFillBase() = base;
    RowFillPitch() = pitch;
    RowFillX0() = x0;
    RowFillRow() = row;
    RowFillXEnd() = xEnd;
    RowFillColour() = static_cast<uint16_t>(colour);

    /* edi = base + row * pitch + x0 + x0 (x0 is added twice, as in the listing) */
    uint32_t p = uint32_t(base) + uint32_t(row) * uint32_t(pitch) + uint32_t(x0) * 2u;
    /* esi = edi + (xEnd - x0) * 2 */
    uint32_t end = p + (uint32_t(xEnd) - uint32_t(x0)) * 2u;
    /* do { write; edi += 2 } while (edi <= esi) with a signed compare (jle) */
    do {
        *reinterpret_cast<uint16_t *>(uintptr_t(p)) = RowFillColour();
        p += 2u;
    } while (static_cast<int32_t>(p) <= static_cast<int32_t>(end));
}

/* 0x188020C0 */
void GuiBlitC::FillColumnSpan(int32_t base, int32_t pitch, int32_t x, int32_t rowStart, int32_t rowEnd, int32_t colour)
{
    ColFillBase() = base;
    ColFillPitch() = pitch;
    ColFillX() = x;
    ColFillRowStart() = rowStart;
    ColFillRowEnd() = rowEnd;
    ColFillColour() = static_cast<uint16_t>(colour);

    uint32_t p = uint32_t(base) + uint32_t(rowStart) * uint32_t(pitch) + uint32_t(x) * 2u;
    int32_t count = rowEnd - rowStart; /* edx; the original keeps it in a register and only the flags matter */
    /* do { write; edi += pitch; } while (--edx > 0) (signed jg) */
    do {
        *reinterpret_cast<uint16_t *>(uintptr_t(p)) = ColFillColour();
        p += uint32_t(pitch);
        --count;
    } while (count > 0);
}

/* 0x188023D0 */
void GuiBlitC::FillDitheredRows(int32_t base, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t rows, int32_t colour)
{
    DitherColour() = colour;
    DitherWidth() = width;
    DitherRows() = rows;
    DitherPitch() = pitch;
    DitherY() = y;
    DitherX() = x;

    /* start = base + 2 * (x + (pitch / 2) * y); pitch / 2 is cdq/sub/sar, i.e. a truncating signed divide by two */
    uint32_t start = uint32_t(base) + 2u * (uint32_t(x) + uint32_t(pitch / 2) * uint32_t(y));
    DitherStart() = static_cast<int32_t>(start);
    DitherRowPtr() = static_cast<int32_t>(start);

    /* esi: -1 when the start is 2 mod 4 (the first row starts one pixel later), toggled at every row end */
    int32_t parity = (start & 2u) ? -1 : 0;
    int32_t rowsLeft = rows;
    do {
        uint32_t p = static_cast<uint32_t>(DitherRowPtr());
        int32_t count = width; /* ebx */
        if (parity != 0) {
            --count;
            p += 2u;
        }
        /* the 16-, 8- and 1-pixel groups of the listing store the even pixels j (word p + 2 * j) for j < count */
        for (int32_t j = 0; j < count; j += 2)
            *reinterpret_cast<uint16_t *>(uintptr_t(p + uint32_t(j) * 2u)) = static_cast<uint16_t>(DitherColour());
        /* row end: rowPtr += pitch, the parity flips, dec/jg on the row count */
        DitherRowPtr() = static_cast<int32_t>(uint32_t(DitherRowPtr()) + uint32_t(pitch));
        parity = ~parity;
        --rowsLeft;
    } while (rowsLeft > 0);
}

/* 0x18802510 */
void GuiBlitC::FillCheckeredRows(int32_t base, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t rows,
                                 int32_t colourA, int32_t colourB)
{
    CheckerArgA() = colourA;
    CheckerArgB() = colourB;
    CheckerWidth() = width;
    CheckerRows() = rows;
    CheckerX() = x;
    CheckerY() = y;
    CheckerPitch() = pitch;

    uint32_t start = uint32_t(base) + 2u * (uint32_t(x) + uint32_t(pitch / 2) * uint32_t(y));
    CheckerStart() = static_cast<int32_t>(start);
    CheckerRowPtr() = static_cast<int32_t>(start);
    /* the slots start as arg6 (0x1880B6FC) and arg7 (0x1880B63C) */
    CheckerSlotB() = colourA;
    CheckerSlotA() = colourB;

    int32_t rowsLeft = rows;
    do {
        int32_t count = CheckerWidth() - 1; /* ebx = width, decremented unconditionally */
        /* cx = slot A, dx = slot B; the slots are stored back swapped (0x1880B6FC = cx, 0x1880B63C = dx) */
        uint16_t even = static_cast<uint16_t>(CheckerSlotA());
        uint16_t odd = static_cast<uint16_t>(CheckerSlotB());
        CheckerSlotB() = even;
        CheckerSlotA() = odd;

        uint32_t p = static_cast<uint32_t>(CheckerRowPtr());
        for (int32_t j = 0; j < count; ++j) {
            uint16_t colour = (j & 1) ? odd : even;
            *reinterpret_cast<uint16_t *>(uintptr_t(p + uint32_t(j) * 2u)) = colour;
        }
        /* row end: edi = rowPtr + pitch, stored back */
        CheckerRowPtr() = static_cast<int32_t>(uint32_t(CheckerRowPtr()) + uint32_t(pitch));
        --rowsLeft;
    } while (rowsLeft > 0);
}

} /* namespace engine::guiengine */
