/*
 * ObjectDrawHardwareSlot2.cpp - GfxEngine.dll 0x18C0A3E0, the hardware object draw of table position 2 (cdecl, six
 * stack arguments, result in al). Listing: scratchpad lst\18c0a3e0.asm (nops removed). Names are GUESSES.
 *
 * What the listing does, in order:
 *  1. info is the object block (ObjectDrawHardwareSlot2::Info). Record at +4 NULL: result 0, nothing else.
 *  2. The header is read with signed words from the larger of the pointers +0x00 (stream) and +0x58 (second):
 *     cols or rows >= 0x200: trace 0x18C38E68 (level 0) and result 0.
 *  3. The overlay record (+0x0C, may be NULL) gives an overhang of the main box: overLeft, overTop, overRight,
 *     overBottom. After the adjustment, a negative left or top, or a right or bottom >= 0x200: traces 0x18C38E1C and
 *     0x18C38DF4 and result 0.
 *  4. fX = x - (mainX + overLeft) * OffsetScale and fY = y - (mainY + overTop) * OffsetScale (x and y are the
 *     arguments >> 16). Four culls return 1 at once: ClipRight < fX; ClipBottom < fY; ClipLeft > Sizes[right - left] + fX;
 *     Sizes[bottom - top] + fY < 0.0. Nothing is cleared then, and the tables are not drawn either.
 *  5. +0x00 is cleared. With a main record (+0x00 nonzero):
 *       - the scratch copies: 0x180 bytes of the record to 0x18C74A40, the palette row (+0x2CB) to 0x18C74BC0 and
 *         the record row (record + (palette + 8) * 64) to 0x18C74C00;
 *       - the main record is drawn only when ClipLeft <= Sizes[mainCols] + fX and not (Sizes[mainRows] + fY < 0.0):
 *         blit 0x18C0B5C0 with flag 1 (it adds the record to the cache list), the row 0x18C74A40, the stream at +12,
 *         the main size, fX, fY, the record flag (+0x5C >> 8), key shadeFactor * 0x10101 and the four overhangs.
 *  6. The overlay (+0x0C nonzero; it is cleared): four culls like step 4 with the main fX and fY but the overlay
 *     sizes (return to the tables, not the result), then blit 0x18C0B5C0 with flag 0: the overlay row (+0x10), the
 *     stream at its +12, its own size, x = float(mainX - overX), y = float(mainY - overY), record flag 0, key
 *     shadeFactor * 0x10101 and the
 *     four overhangs. Without a main record (+0x00 zero) the overlay is skipped.
 *  7. +0x5C is cleared. The table records C (+0x16), B (+0x15) and A (+0x14) are drawn in that order: a nonzero index
 *     clears its byte, takes the record 0x18C7631C[index], places it at x - xOff * scale, y - yOff * scale and, when the
 *     four culls pass, calls the cached-picture helper 0x18C0BCB0 (row 0x18C76758, stream at +12, word +10, kind 0x40,
 *     sizes, the float bits of the position, 0 and 0xFFFFFF). Result 1.
 *
 * The x87 sequences keep the listing's rounding: the positions are float stores (fstp dword), the products are
 * extended-precision. The compares read the FPU status word as the listing does (C0 for "less or unordered").
 * The main-record test that repeats the ClipRight and ClipBottom culls (listing 18C0A688..18C0A6A0) is not repeated
 * here: the status it reads is the one of the step-4 culls, which already passed, so it never jumps.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include <string.h>
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareBlit.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "msvc6.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot2.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

using Info = ObjectDrawHardwareSlot2::Info;

/* 32-bit wrapping arithmetic as the listing does it */
int32_t Add32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

int32_t Sub32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
}

/* the memory at address + offset as the listing reads it: movzx for the unsigned word, movsx for the signed one */
uint16_t WordAt(uint32_t address, uint32_t offset)
{
    uint16_t word;
    memcpy(&word, reinterpret_cast<const void *>(static_cast<uintptr_t>(address + offset)), sizeof word);
    return word;
}

int32_t SignedWordAt(uint32_t address, uint32_t offset)
{
    return static_cast<int16_t>(WordAt(address, offset));
}

uint8_t *BytesAt(uint32_t address)
{
    return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(address));
}

/* fild position; fild offset; fmul scale; fsubp st(1), st: position - offset * scale, stored as a float (fstp dword) */
float OffsetFloat(int32_t position, int32_t offset, const float &scale)
{
    float result;
    __asm__ __volatile__("fildl  %[p]\n\t"
                         "fildl  %[o]\n\t"
                         "fmuls  %[s]\n\t"
                         ".byte 0xDE, 0xE9\n\t" /* fsubp st(1), st: st(1) = st(1) - st(0), pop */
                         "fstps  %[r]\n\t"
                         : [r] "=m"(result)
                         : [p] "m"(position), [o] "m"(offset), [s] "m"(scale)
                         : "st", "st(1)", "memory");
    return result;
}

/* fild a; fstp dword: the integer as a float (exact for the sizes and positions of the draw) */
float IntToFloat(int32_t value)
{
    float result;
    __asm__ __volatile__("fildl  %[v]\n\t"
                         "fstps  %[r]\n\t"
                         : [r] "=m"(result)
                         : [v] "m"(value)
                         : "st", "memory");
    return result;
}

/* fild a; fcomp b (float): the status word; C0 (0x100 in ah) is set when a < b or unordered */
uint16_t CompareIntWithFloat(int32_t a, float b)
{
    uint16_t status;
    __asm__ __volatile__("fildl  %[a]\n\t"
                         "fcomps %[b]\n\t"
                         "fnstsw %[s]\n\t"
                         : [s] "=m"(status)
                         : [a] "m"(a), [b] "m"(b)
                         : "st", "memory");
    return status;
}

/* fild a; fadd b (float); fild c; fcompp: the status word of c against a + b; C0 when c < a + b, C3 when equal */
uint16_t CompareSumWithInt(int32_t a, float b, int32_t c)
{
    uint16_t status;
    __asm__ __volatile__("fildl  %[a]\n\t"
                         "fadds  %[b]\n\t"
                         "fildl  %[c]\n\t"
                         "fcompp\n\t"
                         "fnstsw %[s]\n\t"
                         : [s] "=m"(status)
                         : [a] "m"(a), [b] "m"(b), [c] "m"(c)
                         : "st", "st(1)", "memory");
    return status;
}

/* fild a; fadd b (float); fcomp c (float): the status word of a + b against c; C0 is set when a + b < c */
uint16_t CompareSumWithFloat(int32_t a, float b, float c)
{
    uint16_t status;
    __asm__ __volatile__("fildl  %[a]\n\t"
                         "fadds  %[b]\n\t"
                         "fcomps %[c]\n\t"
                         "fnstsw %[s]\n\t"
                         : [s] "=m"(status)
                         : [a] "m"(a), [b] "m"(b), [c] "m"(c)
                         : "st", "memory");
    return status;
}

/* the float bits of a value that is passed on as a dword argument */
uint32_t FloatBits(float value)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* the trace of the draw: IAT slot 0x18C31000 (BBSupportTracePrintF), level 0 */
void Trace(const char *message)
{
    engine::gfxengine::GfxImports::trace(0u, message);
}

/* the listing's main-record and overlay blits take the key as shadeFactor replicated into the three colour bytes */
uint32_t KeyOf(uint32_t shadeFactor)
{
    return shadeFactor * 0x10101u;
}

/* the overlay record: its blit (listing 18C0A72C..18C0A822). Called only when the main record was handled. */
void DrawOverlay(Info *obj, uint32_t shadeFactor, float fX, float fY, int32_t mainX, int32_t mainY, int32_t overLeft,
                 int32_t overTop, int32_t overRight, int32_t overBottom)
{
    const uint32_t overlay = obj->overlayStream;
    if (overlay == 0)
        return;
    obj->overlayStream = 0;

    const int32_t cols = WordAt(overlay, 0);
    const int32_t rows = WordAt(overlay, 2);
    const int32_t overX = WordAt(overlay, 4);
    const int32_t overY = WordAt(overlay, 6);

    /* the four culls of the overlay: they jump to the tables (not to the result) */
    const float &zero = constants::kZero;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipRight(), fX) & 0x100)
        return;
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipBottom(), fY) & 0x100)
        return;
    if ((CompareSumWithInt(sizes[cols], fX, ObjectDrawGlobals::ClipLeft()) & 0x4100) == 0)
        return;
    if (CompareSumWithFloat(sizes[rows], fY, zero) & 0x100)
        return;

    /* the position against the main record (listing 18C0A7E5..18C0A809: the two header offsets of each) */
    const float x = IntToFloat(Sub32(mainX, overX));
    const float y = IntToFloat(Sub32(mainY, overY));
    engine::gfxengine::objectdraw::ObjectDrawHardwareBlit::Draw(WordAt(overlay, 8), reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(obj->overlayRow)),
                                 BytesAt(overlay + 12), cols, rows, x, y, 0, KeyOf(shadeFactor), overLeft, overRight, overTop,
                                 overBottom, 0);
}

/* one table record (listing 18C0A822.., 18C0A912.., 18C0A9FB..): the index byte is cleared when it is nonzero */
void DrawTable(uint8_t &index, int32_t xPx, int32_t yPx)
{
    const uint8_t which = index;
    index = 0;
    if (which == 0)
        return;

    const uint32_t table = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ObjectDrawGlobals::SecondRecord(which)));
    const int32_t cols = WordAt(table, 0);
    const int32_t rows = WordAt(table, 2);
    const int32_t xOffset = WordAt(table, 4);
    const int32_t yOffset = WordAt(table, 6);
    const int32_t extra = WordAt(table, 10);

    const float &scale = ObjectDrawGlobals::OffsetScale();
    const float x = OffsetFloat(xPx, xOffset, scale);
    const float y = OffsetFloat(yPx, yOffset, scale);

    /* the four culls: a failing one ends this table (the next one is drawn) */
    const float &zero = constants::kZero;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipRight(), x) & 0x100)
        return;
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipBottom(), y) & 0x100)
        return;
    if ((CompareSumWithInt(sizes[cols], x, ObjectDrawGlobals::ClipLeft()) & 0x4100) == 0)
        return;
    if (CompareSumWithFloat(sizes[rows], y, zero) & 0x100)
        return;

    engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run(
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ObjectDrawGlobals::RawSourceRow())), table + 12,
        static_cast<uint32_t>(extra), 0x40, static_cast<uint32_t>(cols), static_cast<uint32_t>(rows), FloatBits(x),
        FloatBits(y), 0, 0xFFFFFFu, 0, 0);
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawHardwareSlot2::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    Info *const obj = reinterpret_cast<Info *>(static_cast<uintptr_t>(info));
    const uint32_t record = obj->record;
    if (record == 0)
        return 0;

    const int32_t xPx = x >> 16;
    const int32_t yPx = y >> 16;
    const uint32_t stream = obj->stream;
    const uint32_t second = obj->second;
    /* listing 18C0A41A..18C0A42E: the larger of the two pointers is the header */
    const uint32_t header = stream > second ? stream : second;

    const int32_t mainCols = SignedWordAt(header, 0);
    const int32_t mainRows = SignedWordAt(header, 2);
    const int32_t mainX = SignedWordAt(header, 4);
    const int32_t mainY = SignedWordAt(header, 6);
    if (mainCols >= 0x200 || mainRows >= 0x200) {
        Trace("GFX ENGINE: A vehicle is too big! No rendering!");
        return 0;
    }

    /* the bounding box: left/top stay 0 without an overlay; the overlay widens it (listing 18C0A46E..18C0A523) */
    const uint32_t overlay = obj->overlayStream;
    int32_t left = 0;
    int32_t top = 0;
    int32_t right = mainCols;
    int32_t bottom = mainRows;
    if (overlay != 0) {
        const int32_t ovCols = SignedWordAt(overlay, 0);
        const int32_t ovRows = SignedWordAt(overlay, 2);
        const int32_t ovX = SignedWordAt(overlay, 4);
        const int32_t ovY = SignedWordAt(overlay, 6);

        const int32_t dx = Add32(Sub32(obj->anchorX, ovX), mainX);
        if (dx >= 0) {
            const int32_t reach = Add32(dx, ovCols);
            if (reach > mainCols)
                right = reach;
            left = 0;
        } else {
            left = dx;
        }

        const int32_t dy = Add32(Sub32(obj->anchorY, ovY), mainY);
        if (dy < 0) {
            top = dy;
            bottom = mainRows;
        } else {
            const int32_t reachY = Add32(dy, ovRows);
            bottom = reachY > mainRows ? reachY : mainRows;
            top = 0;
        }
    }

    int32_t overRight = 0;
    int32_t overBottom = 0;
    int32_t overLeft = 0;
    int32_t overTop = 0;
    if (right > mainCols)
        overRight = Sub32(right, mainCols);
    if (bottom > mainRows)
        overBottom = Sub32(bottom, mainRows);
    if (left < 0)
        overLeft = Sub32(0, left);
    if (top < 0)
        overTop = Sub32(0, top);

    /* the overhangs move the box to the origin (listing 18C0A523..18C0A537) */
    const int32_t boxLeft = Add32(left, overLeft);
    right = Add32(right, overLeft);
    top = Add32(top, overTop);
    bottom = Add32(bottom, overTop);
    if (boxLeft < 0 || top < 0 || bottom >= 0x200 || right >= 0x200) {
        Trace("GFX ENGINE: The building patches exceeds the allowed max size of 512 x 512!");
        Trace("GFX ENGINE: Building won't be rendered!");
        return 0;
    }

    /* the positions, as float: x - (mainX + overLeft) * scale and y - (mainY + overTop) * scale */
    const float &scale = ObjectDrawGlobals::OffsetScale();
    const float fX = OffsetFloat(xPx, Add32(mainX, overLeft), scale);
    const float fY = OffsetFloat(yPx, Add32(mainY, overTop), scale);

    /* the four culls of the listing (18C0A55F..18C0A5F6): a failing one returns 1 and draws nothing */
    const float &zero = constants::kZero;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipRight(), fX) & 0x100)
        return 1;
    if (CompareIntWithFloat(ObjectDrawGlobals::ClipBottom(), fY) & 0x100)
        return 1;
    if ((CompareSumWithInt(sizes[Sub32(right, boxLeft)], fX, ObjectDrawGlobals::ClipLeft()) & 0x4100) == 0)
        return 1;
    if (CompareSumWithFloat(sizes[Sub32(bottom, top)], fY, zero) & 0x100)
        return 1;

    /* the stream is taken (listing 18C0A619) */
    obj->stream = 0;

    if (stream != 0) {
        /* the scratch copies (listing 18C0A628..18C0A684) */
        const uint8_t *recordBytes = BytesAt(record);
        const uint32_t palette = obj->paletteIndex;
        memcpy(ObjectDrawGlobals::ScaleSource(), recordBytes, 0x60 * 4);
        memcpy(ObjectDrawGlobals::PaletteCopy(), ObjectDrawGlobals::PaletteRow(palette), 64);
        memcpy(ObjectDrawGlobals::RecordCopy(), recordBytes + (palette + 8u) * 64u, 64);

        /* the main record is drawn when its two checks pass; otherwise only the overlay is (listing 18C0A6AC..18C0A6DC) */
        const bool colsOk = (CompareSumWithInt(sizes[mainCols], fX, ObjectDrawGlobals::ClipLeft()) & 0x4100) != 0;
        const bool rowsOk = (CompareSumWithFloat(sizes[mainRows], fY, zero) & 0x100) == 0;
        if (colsOk && rowsOk) {
            engine::gfxengine::objectdraw::ObjectDrawHardwareBlit::Draw(WordAt(stream, 8), reinterpret_cast<uint16_t *>(ObjectDrawGlobals::ScaleSource()),
                                         BytesAt(stream + 12), mainCols, mainRows, fX, fY, obj->recordFlagWord >> 8,
                                         KeyOf(shadeFactor), overLeft, overRight, overTop, overBottom, 1);
        }
        DrawOverlay(obj, shadeFactor, fX, fY, mainX, mainY, overLeft, overTop, overRight, overBottom);
    }

    /* listing 18C0A822: the record flag is cleared, then the tables C, B and A */
    obj->recordFlagWord = 0;
    DrawTable(obj->tableC, xPx, yPx);
    DrawTable(obj->tableB, xPx, yPx);
    DrawTable(obj->tableA, xPx, yPx);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
