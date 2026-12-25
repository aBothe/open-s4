/*
 * ObjectDrawSlot3.cpp - GfxEngine.dll 0x18C17350, a software object draw (six arguments, cdecl, result in al).
 *
 * PARTIAL PORT. Ported: the prologue (row scaling, the 256-pixel row copy), the blitter (Blit: the state machine of
 * ObjectDrawSlot4 with the U and C forms and the dithered column of 0x18C337BC), and the first record draw (R2 =
 * info+0x58, listing 18C173CA..18C17B41). NOT ported (the listing is still needed for these ranges):
 *   18C17B4D..18C18ACD  record R1 / R2 draw with the mode word info+0x5C (mode 0 path 18C18ACD, mode 0xFFFF exit,
 *                       scaled path 18C17BC5..18C18ACC with 0x80008001 / mul size arithmetic), passes 18C17D58..18C183B2
 *                       and 18C18B96..18C18E34 (U) and their C forms
 *   18C18E3A..18C1A110  dithered passes 18C1843F / 18C186F7 (mode path), see Blit::dither
 *   18C191F1..18C198FB  group info+0x20 (4 record pointers, stride 4)
 *   18C19952..18C1A113  group info+0x220 (10 entries, stride 16, fields +0 stream, +4 index, +8 x, +0xC y)
 *   18C1A12D..18C1A9A4  group info+0xC8 (21 entries, stride 16), queue writes at 18C1A2C7
 *   18C1AA15..18C1B121  group info+0x34 (5 record pointers)
 *   18C1B127..18C1B90C  pair info+0x50/+0x54;  18C1B90C..18C1C0C2  pair info+0x48/+0x4c
 *   18C1C0C2..18C1C899  group info+0x68 (6 entries, stride 16)
 *   18C1C8AC..18C1D054  second draw from 0x18C76758 with table 0x18C7631C[info+0x16] (no Scale call)
 * Until those are ported, Run() draws only what is listed above and then returns 1: its output is NOT the original's.
 *
 * What the listing does (names are GUESSES):
 *  - info is a pointer to an object block: +0 R1 (stream record), +4 the source row (256 pixels), +0x58 R2, +0x5C a
 *    16-bit mode. A record is a 12-byte header (u16 index of the columns, u16 index of the rows, u16 x and y offsets
 *    that become 16.16 values: round(word << 16 * OffsetScale), subtracted from x and y), then the stream.
 *  - The row is scaled by PixelShade::Scale with a1 when a1 < 0xFF, and the 256 pixels are copied to a local buffer.
 *  - The stream codes and the accumulators are the same as ObjectDrawSlot4 (0 skip, 1 checkerboard shadow, >=2 one
 *    pixel of rowBuf[code]), so the blitter is ObjectDrawSlot4's state machine, with the dithered column added.
 * The 0x18CB7Dxx globals of the listing are members of Blit, not written to memory.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/PixelShade.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3Globals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3.hpp"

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

uint32_t Load32(uint32_t address)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(address));
}

uint16_t Load16(const uint8_t *address)
{
    return *reinterpret_cast<const uint16_t *>(address);
}

/* fild / fmul / fistp qword, the low dword is what the listing subtracts: the FPU's current rounding mode */
int32_t ScaleRound(int32_t value, const float &scale)
{
    int64_t rounded;
    __asm__ __volatile__("fildl %1\n\tfmuls %2\n\tfistpll %0" : "=m"(rounded) : "m"(value), "m"(scale));
    return (int32_t)rounded;
}

} /* namespace */

/* the pixels one source column group moves the output by: (acc + 1.0 + n * step) >> 16, and acc keeps the fraction */
uint32_t ObjectDrawSlot3::Blit::Advance(int32_t n)
{
    const uint32_t product = (uint32_t)n * (uint32_t)step;
    const uint32_t pixels = ((uint32_t)acc + 0x10000u + product) >> 16;
    acc = AddLow16(acc, product);
    return pixels;
}

/* the state machine of ObjectDrawSlot4::Blit::Execute (the same listing loops), plus the dithered column:
 * listing 18C185CE / 18C188F8: when (DitherMask & cols) is set, a colour >= 2 advances the output by one column
 * without a pixel and without adding the step first (the column count is unchanged by it). */
void ObjectDrawSlot3::Blit::Execute()
{
    enum class State {
        ResetCols, RowStart, Accumulate, NoCols, SeekColumn, SeekControl, SeekSave, NextRow, RowFinish, RowEnd, Place,
        Column, Draw, SkipColumn, SkipCount, RunSkip, Fill, FillClipped, FillCount, FillPixels, Done
    };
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
                    state = (yRow > yRowLimit) ? State::Column : State::SkipColumn;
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
            } else if (dither && (ObjectDrawSlot3Globals::DitherMask() & cols) != 0) {
                dst += Advance(1) * 2;
                state = State::Column;
            } else {
                acc = Add32(acc, step);
                state = acc < 0 ? State::Column : State::Draw;
            }
            break;

        case State::Draw:
            do {
                if (!clipped || ((int32_t)dst >= rowMin && (int32_t)dst < rowMax))
                    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst)) = rowBuf[colour];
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
                *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst)) = 0;
                *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst + 4)) = 0;
                *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst + 8)) = 0;
                *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst + 12)) = 0;
                pixels -= 8;
                dst += 16;
            }
            for (;;) {
                if (--pixels < 0)
                    break;
                *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst)) = 0;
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
                    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(dst)) = 0;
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

/* the first record draw: listing 18C173CA..18C17B41 (record info+0x58). The header offsets are 16.16 here:
 * left = (x - round(u16(w2) << 16 * OffsetScale)) >> 16, top likewise from w3. A failed check goes on to the next
 * record (the listing's 18C17B42), so it is not an error. */
static void DrawFirstRecord(const uint8_t *rec, uint32_t rowBuf, int32_t a1, int32_t x, int32_t y)
{
    (void)rowBuf;
    (void)a1;
    const uint16_t w0 = Load16(rec);
    const uint16_t w1 = Load16(rec + 2);
    const int32_t xOff = ScaleRound((int32_t)((uint32_t)Load16(rec + 4) << 16), ObjectDrawGlobals::OffsetScale());
    const int32_t yOff = ScaleRound((int32_t)((uint32_t)Load16(rec + 6) << 16), ObjectDrawGlobals::OffsetScale());
    const int32_t left = Add32(x, -xOff) >> 16;
    const int32_t top = Add32(y, -yOff) >> 16;
    if (left > ObjectDrawGlobals::ClipRight())
        return;
    if (top > ObjectDrawGlobals::ClipBottom())
        return;
    const int32_t *sizes = ObjectDrawGlobals::Sizes();
    const int32_t width = sizes[w0];
    const int32_t height = sizes[w1];
    if (Add32(left, width) < ObjectDrawGlobals::ClipLeft())
        return;
    if (Add32(top, height) < 0)
        return;
    /* the pass checks: the C form also needs left < ClipRight and left + width >= 0 */
    const bool clipped = left < 0 || Add32(left, width) >= ObjectDrawGlobals::ClipRight();
    if (top >= ObjectDrawGlobals::ClipBottom() || Add32(top, height) < 0)
        return;
    if (clipped && (left >= ObjectDrawGlobals::ClipRight() || Add32(left, width) < 0))
        return;

    ObjectDrawSlot3::Blit b = {};
    b.clipped = clipped;
    b.dither = false;
    b.rowBuf = reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(rowBuf));
    b.srcCols = w0;
    b.step = *ObjectDrawGlobals::Step();
    b.fracStart = ObjectDrawGlobals::FracStart();
    b.pitch = ObjectDrawGlobals::Pitch();
    b.rowBytes = ObjectDrawGlobals::RowBytes();
    b.clipMin = ObjectDrawGlobals::SurfaceMin();
    b.clipMax = ObjectDrawGlobals::SurfaceMax();
    b.yRow = top;
    b.cols = w0;
    b.rowBase = ObjectDrawGlobals::SurfaceBase() + (uint32_t)(top - 1) * (uint32_t)b.pitch;
    b.dst = b.rowBase + (uint32_t)left * 2;
    b.savedDst = b.dst;
    b.in = rec + 12;
    b.savedIn = b.in;
    b.savedRowOfs = 0;
    b.savedCols = w0;
    b.savedAccOfs = b.fracStart;
    b.savedAcc = b.fracStart;
    b.Execute();
}

uint8_t CC_CDECL ObjectDrawSlot3::Run(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6)
{
    const uint32_t rec1 = Load32(info);
    const uint32_t row = Load32(info + 4);
    const uint32_t rec2 = Load32(info + 0x58);
    if (row == 0)
        return 0;

    /* the row: scaled by a1 when a1 < 0xFF, then copied to a local buffer (listing 18C17379..18C173AF) */
    uint16_t localRow[256];
    uint32_t rowBuf = row;
    if (static_cast<int32_t>(a1) < 0xff) {
        uint16_t *scaled = reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(row));
        engine::gfxengine::PixelShade::Scale(&scaled, static_cast<int32_t>(a1));
        const uint16_t *src = scaled;
        for (int i = 0; i < 256; ++i)
            localRow[i] = src[i];
        rowBuf = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(localRow));
    }

    /* the first record (info+0x58) is drawn when the second one (info+0) is there too (listing 18C173CA) */
    if (rec2 != 0 && rec1 != 0)
        DrawFirstRecord(reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(rec2)), rowBuf, (int32_t)a1, x, y);

    /* the info+0 record with the mode word info+0x5C, then the record groups from where it left off */
    GroupFrame frame = {};
    frame.info = info;
    frame.a1 = a1;
    frame.x = x;
    frame.y = y;
    frame.row = rowBuf;
    frame.queue = a5;
    frame.queueCount = a6;
    const ModeExit exit = DrawModeRecords(info, x, y, reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(rowBuf)), frame);
    DrawGroups(exit == ModeExit::Groups ? GroupStage::Info20 : exit == ModeExit::Group220 ? GroupStage::Info220 : GroupStage::Second,
               frame);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
