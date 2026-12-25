/*
 * ObjectDrawHardwareBlit.cpp - GfxEngine.dll 0x18C0B5C0 (cdecl, fourteen stack arguments, no result). Listing:
 * scratchpad lst\18c0b5c0.asm (nops removed). The names are GUESSES from the use of the arguments.
 *
 * Stack arguments (the callers push them; [ebp+0x08] is pushed but never read):
 *   +0x0C rowBuf (16-bit pixels, indexed by the stream's colour code)   +0x10 stream
 *   +0x14 bodyWidth  (source columns of a row)                          +0x18 bodyHeight
 *   +0x1C x (float)  +0x20 y (float)                                    +0x24 recordFlag (Append's argument 8)
 *   +0x28 key        +0x2C left +0x30 right +0x34 top +0x38 bottom       +0x3C flag (byte)
 * The entry is width = bodyWidth + left + right, height = bodyHeight + top + bottom; both must be 0..0x200.
 *
 * flag set (0x18C0B607..0x18C0BB4B): AddEntry on the cache manager (Flush and a second AddEntry when the first fails),
 * the entry index (keyCount - 1), BltStrips of the strips, LockSurface0, the blit with zero and 0x7000 fills
 * (0x18C0B778 blitter), UnlockSurface0 and GfxRecordTable::Append.
 * flag clear (0x18C0BB4D..0x18C0BC91): LockSurface0, the position from x and y (rounded with fistp), the blit that shades
 * the pixels already there (0x18C0BBD9 blitter), UnlockSurface0. Nothing is appended.
 *
 * Blit codes of the stream (both blitters): a code above 1 writes rowBuf[code] to one pixel; code 0 is a run of
 * transparent pixels (count byte); code 1 is a run of count pixels (0x7000 with the flag set, shade with it clear),
 * and a count of 0 ends the stream. A row ends when its bodyWidth columns are used; a run longer than the rest of the
 * row goes on in the next row (the zero-fill blitter only; the shade blitter also wraps a skip). The stores of the
 * listing's globals are kept (see ObjectDrawHardwareBlitGlobals.hpp).
 */
#include <stdint.h>
#include <string.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/CacheCalls.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareBlitGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareBlit.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

using Globals = ObjectDrawHardwareBlitGlobals;

/* 32-bit wrapping arithmetic as the listing does it */
int32_t Add32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

int32_t Mul32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b));
}

/* cdq; sub eax,edx; sar eax,1: the product halved toward zero */
int32_t HalfOfProduct(int32_t product)
{
    const int32_t sign = product >> 31;
    return Add32(product, -sign) >> 1;
}

/* fld dword; fistp qword: the value rounded by the FPU, its low dword (listing 0x18C0BB4D..0x18C0BB65) */
int32_t RoundLow32(float value)
{
    int64_t rounded;
    __asm__ __volatile__("flds %1\n\tfistpll %0" : "=m"(rounded) : "m"(value) : "st");
    return static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(rounded)));
}

uint32_t FloatBits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

uint16_t *PixelsAt(uint32_t address)
{
    return reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(address));
}

/* the cache manager of the current device: the pointer at +0x700 of the device (no named field yet; inside
 * GfxDevice::reserved6FC) */
GfxCacheManager *CurrentCache()
{
    return *reinterpret_cast<GfxCacheManager **>(reinterpret_cast<uint8_t *>(GfxDevice::Current()) + 0x700);
}

/* writes value to the pixels x+1 .. x+count (inc edx; store loop; dec edx); returns the index of the last one.
 * The listing's loops are do-while loops: a count of 0 would run on through memory there; here it writes nothing. */
int32_t FillRun(uint32_t dst, int32_t x, int32_t count, uint16_t value)
{
    for (int32_t k = 1; k <= count; ++k)
        PixelsAt(dst)[x + k] = value;
    return x + count;
}

/* the shade of an existing pixel (listing 0x18C0BC2E..0x18C0BC68): transparent becomes 0x7000; otherwise the colour
 * is halved (bits 1..3 of each nibble) and the top nibble becomes 0xA (for 0x7000) or 0xF */
uint16_t ShadePixel(uint16_t pixel)
{
    if (pixel == 0)
        return 0x7000;
    const uint32_t top = (pixel == 0x7000) ? 0xA000u : 0xF000u;
    return static_cast<uint16_t>(top | ((static_cast<uint32_t>(pixel) & 0xEEEu) >> 1));
}

/* the blitter with the fills (flag set, listing 0x18C0B778..0x18C0B94E and 0x18C0BA2D..0x18C0BB10) */
void BlitWithFill(uint16_t *rowBuf, const uint8_t *in, uint32_t dstStart, int32_t columns, int32_t pitch)
{
    uint32_t dst = dstStart;   /* edi: the row */
    int32_t cols = columns;    /* ecx: columns left in the row */
    int32_t x = -1;            /* edx: the index of the last pixel written in the row */

    for (;;) {
        const uint8_t code = *in++;
        if (code > 1) {
            /* 0x18C0B767: one pixel */
            ++x;
            PixelsAt(dst)[x] = rowBuf[code];
            --cols;
        } else if (code == 1) {
            /* 0x18C0BA2D: a run of 0x7000; a count of 0 is the end of the stream */
            const int32_t count = *in;
            if (count == 0) {
                /* 0x18C0B964: the rest of the row is transparent, then the blit ends */
                for (int32_t k = 1; k <= cols; ++k)
                    PixelsAt(dst)[x + k] = 0;
                return;
            }
            ++in;
            x = FillRun(dst, x, count, 0x7000);
            cols -= count;
        } else {
            /* 0x18C0B785: a run of transparent pixels */
            const int32_t count = *in++;
            if (count <= cols) {
                /* 0x18C0B888 */
                x = FillRun(dst, x, count, 0);
                cols -= count;
            } else {
                /* 0x18C0B796: the rest of this row, then the rest of the run in the next row */
                const int32_t rest = count - cols;
                FillRun(dst, x, cols, 0);
                dst = Add32(static_cast<int32_t>(dst), pitch);
                cols = columns;
                x = FillRun(dst, -1, rest, 0);
                cols -= rest;
            }
        }
        if (cols > 0)
            continue;
        /* 0x18C0B94E: the row is done, the next one starts */
        dst = Add32(static_cast<int32_t>(dst), pitch);
        cols = columns;
        x = -1;
    }
}

/* the blitter that shades the pixels already there (flag clear, listing 0x18C0BBD9..0x18C0BC79) */
void BlitShade(uint16_t *rowBuf, const uint8_t *in, uint32_t dstStart, int32_t columns, int32_t pitch)
{
    uint32_t dst = dstStart;
    int32_t cols = columns;
    int32_t x = -1;

    for (;;) {
        const uint8_t code = *in++;
        if (code > 1) {
            /* 0x18C0BBCC: one pixel */
            ++x;
            PixelsAt(dst)[x] = rowBuf[code];
            --cols;
        } else if (code == 1) {
            /* 0x18C0BC20: shade a run; a count of 0 is the end of the stream */
            const int32_t count = *in;
            if (count == 0)
                return;
            ++in;
            cols -= count;
            for (int32_t k = 1; k <= count; ++k) {
                uint16_t *pixel = &PixelsAt(dst)[x + k];
                *pixel = ShadePixel(*pixel);
            }
            x += count;
        } else {
            /* 0x18C0BBE2: a skip; a run longer than the rest of the row goes on in the next row */
            const int32_t count = *in++;
            if (count <= cols) {
                x += count;
                cols -= count;
            } else {
                const int32_t rest = count - cols;
                dst = Add32(static_cast<int32_t>(dst), pitch);
                cols = columns;
                x = -1 + rest;
                cols -= rest;
            }
        }
        if (cols > 0)
            continue;
        /* 0x18C0BC0D: the row is done */
        dst = Add32(static_cast<int32_t>(dst), pitch);
        cols = columns;
        x = -1;
    }
}

} /* namespace */

/* 0x18C0B5C0 (cdecl, fourteen stack arguments, no result) */
void ObjectDrawHardwareBlit::Draw(uint32_t /*unusedArgument*/, uint16_t *rowBuf, const uint8_t *stream,
                                  int32_t bodyWidth, int32_t bodyHeight, float x, float y, uint32_t recordFlag,
                                  uint32_t key, int32_t left, int32_t right, int32_t top, int32_t bottom,
                                  uint8_t flag)
{
    /* 0x18C0B5CC..0x18C0B5FB: the entry size (esi = width, edi = height); both must be 0..0x200 */
    const int32_t width = Add32(Add32(bodyWidth, left), right);
    const int32_t height = Add32(Add32(bodyHeight, top), bottom);
    if ((width | height) < 0 || height > 0x200 || width > 0x200) {
        /* 0x18C0BC92: trace (level 0, width, height); no other work */
        ((GfxTraceFn)IAT_PTR(0x18C31000))(0u, "GFX ENGINE: DATA ERROR: Multilayerobject exceeds too big! Width:%d Height:%d", width, height);
        return;
    }

    if (flag != 0) {
        /* 0x18C0B607..0x18C0B6AD: add the entry (a second try after Flush), keep its index, blit its strips */
        if (static_cast<uint8_t>(CacheCalls::AddEntry(CurrentCache(), x, y, width, height, key, 0, &Globals::EntryX(),
                                                          &Globals::EntryY())) == 0) {
            CacheCalls::Flush();
            CacheCalls::AddEntry(CurrentCache(), x, y, width, height, key, 0, &Globals::EntryX(), &Globals::EntryY());
        }
        const uint32_t index = CurrentCache()->keyCount - 1;
        Globals::EntryIndex() = static_cast<int32_t>(index);
        const uint32_t hr = CacheCalls::BltStrips(CurrentCache(), static_cast<int32_t>(index), top, bottom, left, right,
                                                      CameraViewState::CachePageBit1());
        if (hr != 0)
            GfxRuntime::ReportError(hr, "EraseRectangularBuildingExtensions");
    }

    /* 0x18C0B6BB..0x18C0B6FC: lock the cache surface; the first pixel of the entry is
     * surface + 2 * (half(pitch * (entryY + top)) + entryX + left) */
    uint32_t pitch = 0;
    uint32_t surface = 0;
    CacheCalls::LockSurface0(CurrentCache(), &pitch, &surface);
    const int32_t rowsOfEntry = Add32(static_cast<int32_t>(Globals::EntryY()), top);
    const int32_t firstOffset = Add32(Add32(HalfOfProduct(Mul32(rowsOfEntry, static_cast<int32_t>(pitch))),
                                            static_cast<int32_t>(Globals::EntryX())),
                                      left);
    uint32_t dst = surface + static_cast<uint32_t>(firstOffset) * 2u;

    if (flag != 0) {
        /* 0x18C0B70A..0x18C0BB4A: the flag set blit */
        Globals::SourceRow() = rowBuf;
        Globals::Stream() = stream;
        Globals::Pitch() = static_cast<int32_t>(pitch);
        Globals::Dst() = PixelsAt(dst);
        Globals::Columns() = bodyWidth;
        Globals::BodyHeight() = bodyHeight;
        Globals::StepValue() = *ObjectDrawGlobals::Step();

        BlitWithFill(rowBuf, stream, dst, bodyWidth, static_cast<int32_t>(pitch));
        CacheCalls::UnlockSurface0(CurrentCache());
        CacheCalls::Append(key, FloatBits(x), FloatBits(y), 1, static_cast<uint8_t>(Globals::EntryIndex()), 0,
                               0x10, static_cast<uint8_t>(recordFlag));
        return;
    }

    /* 0x18C0BB4D..0x18C0BBA5: the flag clear blit; its position is moved by x (a column) and y (rows of pitch) */
    const int32_t rowsOffset = HalfOfProduct(Mul32(RoundLow32(y), static_cast<int32_t>(pitch)));
    dst = dst + static_cast<uint32_t>(Add32(rowsOffset, RoundLow32(x))) * 2u;

    Globals::ShadePitch() = static_cast<int32_t>(pitch);
    Globals::ShadeBodyHeight() = bodyHeight;
    Globals::ShadeStream() = stream;
    Globals::ShadeSourceRow() = rowBuf;
    Globals::ShadeStepValue() = *ObjectDrawGlobals::Step();
    Globals::ShadeDst() = PixelsAt(dst);
    Globals::ShadeColumns() = bodyWidth;

    BlitShade(rowBuf, stream, dst, bodyWidth, static_cast<int32_t>(pitch));
    CacheCalls::UnlockSurface0(CurrentCache());
}

} /* namespace engine::gfxengine::objectdraw */
