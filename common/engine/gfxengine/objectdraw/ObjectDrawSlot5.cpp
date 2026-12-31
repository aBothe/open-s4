/*
 * ObjectDrawSlot5.cpp - GfxEngine.dll 0x18C22550, a software object draw (slot 5 of ObjectProcs).
 *
 * Copy of the slot 4 draw (ObjectDrawSlot4.cpp, 0x18C1E790). The body from the first pushal on is the same listing text
 * as slot 4 (the instruction-by-instruction diff is empty, the global addresses included). What differs is the entry:
 *  - no call to PixelShade::Scale and shadeFactor is not read: the row is 0x18C76758 as it is (its NULL check too, result 0);
 *  - the record comes from table 0x18C7631C, not 0x18C6646C;
 *  - the two header offsets are word << 16 before the float scale (ScaleRound of the shifted word), then >> 16 as before.
 * Everything else (the sizes, the clip tests, the clipped / unclipped choice, the stream) is as in slot 4.
 *
 * GUESS: the names, as in the slot 4 draw. What the listing does, as far as it was read:
 *  - The record at ObjectDrawGlobals::SecondRecord(info): words 0 and 1 (source columns and rows) index the size table;
 *    words 2 and 3 are offsets, each shifted left 16 bits, scaled by OffsetScale() (ScaleRound) and subtracted from
 *    x / y, then shifted right 16 bits. The stream starts 12 bytes into the record.
 *  - Rows are walked from top to bottom. Per row the stream is read one source column per byte:
 *      byte >= 2: one output pixel of colour rowBuf[byte] (the accumulator adds the step per column and writes a
 *                 pixel for each whole 1.0 of it);
 *      byte 0, count n: skip n columns, moving the output on by their share of the step;
 *      byte 1, count n: n columns of zero pixels in a checkerboard (every other pixel), the shadow of the object;
 *      count 0 after byte 1 (or after the seek codes) ends the stream: the result is 1.
 *  - Before a row's first pixel the stream is walked to the first visible column without drawing (SeekColumn).
 *  - The unclipped body (18C2269A) draws every pixel; the clipped one (18C22942) draws only the pixels between rowMin
 *    and rowMax of its row, and its checkerboard fill is written one pixel at a time.
 *  - The result is 1, except 0 when the raw source row pointer is NULL.
 * The 0x18CB7Dxx/0x18CB7Exx globals of the listing are members of Blit, not written to memory. The header also writes
 * the stack slot of its argument info ([ebp+0x14]) as scratch; that is not kept here, nothing reads it later.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot5.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* 32-bit add as the listing does it (wraps, no trap) */
int32_t Add32(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

/* 32-bit subtract as the listing does it (sub ecx, edi: wraps, no trap) */
int32_t Sub32(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a - (uint32_t)b);
}

/* add cx, ax: the low word of acc gets the low word of product, the high word is unchanged */
int32_t AddLow16(int32_t acc, uint32_t product)
{
    return (int32_t)(((uint32_t)acc & 0xFFFF0000u) | (((uint32_t)acc + product) & 0xFFFFu));
}

uint16_t *PixelAt(uint32_t address)
{
    return reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(address));
}

/* movzx ecx, word; shl ecx, 16: the header word in the high half of a dword (fild reads it signed) */
int32_t ShiftedWord(uint16_t word)
{
    return (int32_t)((uint32_t)word << 16);
}

/* fild / fmul / fistp qword: the header value times the float factor, rounded by the FPU's mode */
int32_t ScaleRound(int32_t value, const float &scale)
{
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(scale));
    return static_cast<int32_t>(__builtin_llrint(static_cast<double>(product)));
}

} /* namespace */

/* the pixels one source column group moves the output by: (acc + 1.0 + n * step) >> 16, and acc keeps the fraction */
uint32_t ObjectDrawSlot5::Blit::Advance(int32_t n)
{
    const uint32_t product = (uint32_t)n * (uint32_t)step;
    const uint32_t pixels = ((uint32_t)acc + 0x10000u + product) >> 16;
    acc = AddLow16(acc, product);
    return pixels;
}

void ObjectDrawSlot5::Blit::Execute()
{
    State state = State::ResetCols;
    for (;;) {
        switch (state) {
        case State::ResetCols:
            cols = 0;
            state = State::RowStart;
            break;

        case State::RowStart:
            dst = savedDst;
            acc = fracStart;
            ofs = savedAccOfs;
            state = State::Accumulate;
            break;

        case State::Accumulate:
            ofs = Add32(ofs, step);
            state = ofs < 0 ? State::NoCols : State::NextRow;
            break;

        case State::NoCols:
            savedAccOfs = ofs;
            if (cols <= 0)
                cols = Add32(cols, srcCols);
            state = State::SeekColumn;
            break;

        case State::SeekColumn:
            if (*in++ <= 1)
                state = State::SeekControl;
            else
                state = (--cols > 0) ? State::SeekColumn : State::SeekSave;
            break;

        case State::SeekControl: {
            const uint8_t count = *in++;
            if (count == 0) {
                state = State::Done;
                break;
            }
            cols -= count;
            state = (cols <= 0) ? State::SeekSave : State::SeekColumn;
            break;
        }

        case State::SeekSave:
            savedIn = in;
            state = State::Accumulate;
            break;

        case State::NextRow:
            dst += (uint32_t)pitch;
            if (clipped) {
                rowBase += (uint32_t)pitch;
                rowMin = (int32_t)rowBase >= clipMin ? (int32_t)rowBase : clipMin;
                rowMax = Add32(rowMin, rowBytes);
                if (rowMax >= clipMax)
                    rowMax = clipMax;
            }
            ++yRow;
            cols = Add32(cols, srcCols);
            ofs = Add32(ofs, -0x10000);
            state = ofs < 0 ? State::RowEnd : State::RowFinish;
            break;

        case State::RowFinish:
            ofs = Add32(ofs, -step);
            in = savedIn;
            savedAccOfs = ofs;
            ofs = savedRowOfs;
            savedDst = dst;
            cols = savedCols;
            acc = savedAcc;
            state = State::Place;
            break;

        case State::RowEnd:
            savedAccOfs = ofs;
            savedDst = dst;
            ofs = (int32_t)Advance(Add32(srcCols, -cols));
            savedRowOfs = ofs;
            savedCols = cols;
            savedAcc = acc;
            savedIn = in;
            state = State::Place;
            break;

        case State::Place:
            dst += (uint32_t)ofs * 2;
            if (clipped) {
                if ((int32_t)dst < Add32(clipMin, rowBytes)) {
                    state = (yRow > 0) ? State::Column : State::SkipColumn;
                    break;
                }
            } else if ((int32_t)dst < clipMin) {
                state = State::SkipColumn;
                break;
            }
            state = ((int32_t)dst >= clipMax) ? State::Done : State::Column;
            break;

        case State::Column:
            if (--cols < 0) {
                state = State::ResetCols;
                break;
            }
            colour = *in++;
            if (colour == 0) {
                state = State::RunSkip;
            } else if (colour == 1) {
                state = clipped ? State::FillClipped : State::Fill;
            } else {
                acc = Add32(acc, step);
                state = acc < 0 ? State::Column : State::Draw;
            }
            break;

        case State::Draw:
            do {
                if (!clipped || ((int32_t)dst >= rowMin && (int32_t)dst < rowMax))
                    *PixelAt(dst) = rowBuf[colour];
                dst += 2;
                acc = Add32(acc, -0x10000);
            } while (acc >= 0);
            state = State::Column;
            break;

        case State::SkipColumn:
            if (--cols < 0) {
                state = State::ResetCols;
                break;
            }
            state = (*in++ <= 1) ? State::SkipCount : State::SkipColumn;
            break;

        case State::SkipCount: {
            ++cols;
            const uint8_t count = *in++;
            if (count == 0) {
                state = State::Done;
                break;
            }
            cols -= count;
            state = (cols < 0) ? State::RowStart : State::SkipColumn;
            break;
        }

        case State::RunSkip: {
            ++cols;
            const uint8_t count = *in++;
            cols -= count;
            if (cols < 0) {
                state = State::RowStart;
                break;
            }
            dst += Advance(count) * 2;
            state = State::Column;
            break;
        }

        case State::Fill: {
            ++cols;
            const uint8_t count = *in++;
            if (count == 0) {
                state = State::Done;
                break;
            }
            cols -= count;
            int32_t pixels = (int32_t)Advance(count);
            const uint32_t end = dst + (uint32_t)pixels * 2;
            if ((((uint32_t)yRow << 1) & 2) != (dst & 2)) {
                --pixels;
                dst += 2;
            }
            while (pixels >= 8) {
                *PixelAt(dst) = 0;
                *PixelAt(dst + 4) = 0;
                *PixelAt(dst + 8) = 0;
                *PixelAt(dst + 12) = 0;
                pixels -= 8;
                dst += 16;
            }
            for (;;) {
                if (--pixels < 0)
                    break;
                *PixelAt(dst) = 0;
                --pixels;
                dst += 4;
            }
            dst = end;
            state = State::Column;
            break;
        }

        case State::FillClipped: {
            ++cols;
            const uint8_t count = *in++;
            if (count == 0) {
                state = State::Done;
                break;
            }
            cols -= count;
            ofs = (dst & 2) ? 2 : -1;
            if (yRow & 1)
                ofs = -ofs;
            fillCount = (int32_t)count + 1;
            state = State::FillCount;
            break;
        }

        case State::FillCount:
            if (--fillCount == 0) {
                state = State::Column;
                break;
            }
            acc = Add32(acc, step);
            state = acc < 0 ? State::FillCount : State::FillPixels;
            break;

        case State::FillPixels:
            do {
                ofs = -ofs;
                if (ofs >= 0 && (int32_t)dst >= rowMin && (int32_t)dst < rowMax)
                    *PixelAt(dst) = 0;
                dst += 2;
                acc = Add32(acc, -0x10000);
            } while (acc >= 0);
            state = State::FillCount;
            break;

        case State::Done:
            return;
        }
    }
}

uint8_t CC_CDECL ObjectDrawSlot5::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    /* shadeFactor is not read: slot 5 does not scale the row */
    (void)shadeFactor;
    (void)unusedFifth;
    (void)unusedSixth;
    if (ObjectDrawGlobals::RawSourceRow() == NULL)
        return 0;
    const uint8_t *record = ObjectDrawGlobals::SecondRecord(info);
    if (record == NULL)
        return 1;

    const uint16_t *words = (const uint16_t *)record;
    const int32_t srcCols = words[0];
    const int32_t srcRows = words[1];
    const float &offsetScale = ObjectDrawGlobals::OffsetScale();
    const int32_t left = Sub32(x, ScaleRound(ShiftedWord(words[2]), offsetScale)) >> 16;
    const int32_t top = Sub32(y, ScaleRound(ShiftedWord(words[3]), offsetScale)) >> 16;

    if (left > ObjectDrawGlobals::ClipRight())
        return 1;
    if (top > ObjectDrawGlobals::ClipBottom())
        return 1;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    const int32_t width = sizes[srcCols];
    const int32_t height = sizes[srcRows];
    if (Add32(left, width) < ObjectDrawGlobals::ClipLeft())
        return 1;
    if (Add32(top, height) < 0)
        return 1;

    uint16_t *row = ObjectDrawGlobals::RawSourceRow();

    Blit b = {};
    b.clipped = left < 0 || Add32(left, width) >= ObjectDrawGlobals::ClipRight();
    b.rowBuf = row;
    b.srcCols = srcCols;
    b.step = *ObjectDrawGlobals::Step();
    b.fracStart = ObjectDrawGlobals::FracStart();
    b.pitch = ObjectDrawGlobals::Pitch();
    b.rowBytes = ObjectDrawGlobals::RowBytes();
    b.clipMin = ObjectDrawGlobals::SurfaceMin();
    b.clipMax = ObjectDrawGlobals::SurfaceMax();
    b.yRow = top;

    /* the checks of the two variants before their first row (both end in 1) */
    if (top >= ObjectDrawGlobals::ClipBottom() || Add32(top, height) < 0)
        return 1;
    if (b.clipped && (left >= ObjectDrawGlobals::ClipRight() || Add32(left, width) < 0))
        return 1;

    /* the first byte of the row above, then the destination pixel (two bytes per pixel) */
    b.rowBase = ObjectDrawGlobals::SurfaceBase() + (uint32_t)(top - 1) * (uint32_t)b.pitch;
    b.dst = b.rowBase + (uint32_t)left * 2;
    b.savedDst = b.dst;
    b.in = record + 12;
    b.savedIn = b.in;
    b.savedRowOfs = 0;
    b.savedCols = srcCols;
    b.savedAccOfs = b.fracStart;
    b.savedAcc = b.fracStart;
    b.Execute();
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
