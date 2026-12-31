/*
 * ObjectDrawBlit.cpp - the pass loops of GfxEngine.dll 0x18C1EF70 (ObjectDrawSlot2). The states are those of the
 * software object draw ObjectDrawSlot4 (0x18C1E790, verified), with the three differences the listing of 0x18C1EF70
 * has:
 *  - Place tests a clipped pixel against yLimit (0x18CB7E10 / 0x18CB7DC0 of the listing) where Slot4 tests yRow > 0;
 *  - a colour column the dither mask (0x18C337BC) selects is skipped by one column without reading a stream byte
 *    (DitherSkip: listing 18C1FA77, 18C1FDA1, the 'test dword ptr [0x18c337bc], ebx' of the two dither passes);
 *  - the clip window of a pass (clipMin, clipMax) is a parameter: the scaled passes use their own row bounds.
 * The stream format: a byte 0 with count n skips n columns; a byte 1 with count n fills n columns of zero pixels in a
 * checkerboard (the shadow); any other byte is one colour column. Count 0 after a control byte ends the stream.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/ObjectDrawBlit.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* 32-bit add as the listing does it (wraps, no trap) */
int32_t Add32(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a + (uint32_t)b);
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

} /* namespace */

/* the pixels one source column group moves the output by: (acc + 1.0 + n * step) >> 16, and acc keeps the fraction */
uint32_t ObjectDrawBlit::Advance(int32_t n)
{
    const uint32_t product = (uint32_t)n * (uint32_t)step;
    const uint32_t pixels = ((uint32_t)acc + 0x10000u + product) >> 16;
    acc = AddLow16(acc, product);
    return pixels;
}

void ObjectDrawBlit::Execute()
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
                    state = (yRow > yLimit) ? State::Column : State::SkipColumn;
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
            } else if (dither && (ditherMask & cols) != 0) {
                state = State::DitherSkip;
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

        case State::DitherSkip:
            /* listing: inc ebx / mov eax, 1 / sub ebx, eax: the column the colour byte took is skipped again */
            if (cols < 0) {
                state = State::RowStart;
                break;
            }
            dst += Advance(1) * 2;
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

} /* namespace engine::gfxengine::objectdraw */
