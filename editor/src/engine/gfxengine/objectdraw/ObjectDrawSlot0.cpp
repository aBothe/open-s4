/*
 * ObjectDrawSlot0.cpp - the software object draw at GfxEngine.dll 0x18C160A0 (ObjectDrawSlot0.hpp).
 *
 * What it draws: an RLE object, scaled by two offsets and the zoom factor. The info block (cdecl, fourth argument) has the stream
 * pointer at +0 (taken and cleared), a data block at +4 (0x180 bytes are copied to 0x18C74A40; a palette row is copied
 * from it, and from 0x18C737E0 + palette * 64), flags at +0x14 / +0x15 / +0x16 (a record index each, into the queues
 * after the draw) and the palette index at +0x2CB. Copies: 0x180 bytes from data to 0x18C74A40; 64 bytes from
 * 0x18C737E0 + palette * 64 to 0x18C74BC0; 64 bytes from data + (palette + 8) * 64 to 0x18C74C00.
 *
 * Stream: four header bytes b0 b1 b2 b3 (the source units per row, the two extent indices, the X and Y offsets:
 * b2 and b3 are scaled by ScaleFactor and subtracted from x and y), then four bytes not read, then the rows. A row
 * has b0 units. A byte >= 2 is one unit: the scaled row pixel [byte] is written as often as the horizontal accumulator
 * says (a stretch). A byte 0 is a transparent run and a byte 1 a checkerboard shadow run; both are followed by a count
 * byte n (n = 0 ends the stream; a byte 0 run also advances by n units). A row is drawn once per vertical step; a
 * vertical step may replay the same source row or skip one. The original's register spill slots (0x18CB7Dxx/0x18CB7Exx)
 * are C++ locals here.
 *
 * The code keeps the original's control flow (labels, the same compares: signed jl/jg for the accumulators and
 * positions, unsigned for the byte compares) so the writes are the same. shadeFactor is the factor of PixelShade::Scale.
 * GUESS: the names of the extent table, the queues and the record fields.
 */
#include <string.h>
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0Globals.hpp"
#include "engine/gfxengine/PixelShade.hpp"

namespace engine::gfxengine::objectdraw {

bool ObjectDrawSlot0::Negative(uint32_t value) { return static_cast<int32_t>(value) < 0; }

uint32_t ObjectDrawSlot0::AddLow16(uint32_t acc, uint32_t value)
{
    return (acc & 0xFFFF0000u) | ((acc + value) & 0xFFFFu);
}

int32_t ObjectDrawSlot0::PixelsOf(uint32_t acc, uint32_t value)
{
    return static_cast<int32_t>((acc + 0x10000u + value) >> 16);
}

int32_t ObjectDrawSlot0::ScaleRound(int32_t value)
{
    int64_t rounded;
    const float &scale = ObjectDrawSlot0Globals::ScaleFactor();
    /* fild; fmul dword; fistp qword: the rounding is the FPU control word's, as in the original */
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[s]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(rounded)
                     : [v] "m"(value), [s] "m"(scale)
                     : "st");
    return static_cast<int32_t>(rounded);
}

/* ---- the unclipped blitter: the original's 0x18C16262 .. 0x18C16500 ---- */
void ObjectDrawSlot0::BlitUnclipped(const Blit &b)
{
    const uint16_t *row = b.row;
    const uint8_t *stream = b.stream;     /* esi */
    const uint32_t step = static_cast<uint32_t>(b.step);
    const int32_t pitch = ObjectDrawSlot0Globals::SurfacePitch();
    const int32_t rowUnits = b.units;     /* [e00] = b0 */
    int32_t units = 0;                    /* ebx: source units left in this row */
    int32_t ys = b.ys;                    /* [e14]: the row index, counted up per drawn row */
    uint8_t *dst = nullptr;               /* edi */
    uint32_t acc = 0;                     /* ecx: the horizontal accumulator */
    uint32_t vAcc = 0;                    /* [e38]: the vertical accumulator */
    int32_t advance = 0;                  /* edx at the check: pixels to skip before the row */
    uint8_t *rowBase = nullptr;           /* [e28] */
    const uint8_t *savedStream = nullptr; /* [e2c] */
    int32_t savedAdvance = 0;             /* [e30] */
    int32_t savedUnits = 0;               /* [e34] */
    uint32_t savedAcc = 0;                /* [e3c] */

    if (ys >= ObjectDrawSlot0Globals::ClipBottom())
        return;
    if (ys + b.t1 < 0)
        return;
    dst = ObjectDrawSlot0Globals::SurfaceBase() + (ys - 1) * pitch + 2 * b.xs;
    rowBase = dst;
    savedStream = stream;
    savedAdvance = 0;
    savedUnits = rowUnits;
    vAcc = b.acc0;
    savedAcc = b.acc0;
    goto RowStart;

RowStart: /* 0x18C1631C */
    units = 0;
RowEnter: /* 0x18C1631E */
    dst = rowBase;
    acc = b.acc0;
VStep: /* 0x18C16330 */
    vAcc += step;
    if (Negative(vAcc))
        goto VSkip;
    dst += pitch;
    ys += 1;
    units += rowUnits;
    vAcc -= 0x10000u;
    if (Negative(vAcc))
        goto One;
    /* the row is drawn again from the saved state (the same source row, one more dest row) */
    vAcc -= step;
    stream = savedStream;
    advance = savedAdvance;
    rowBase = dst;
    units = savedUnits;
    acc = savedAcc;
    goto Check;

One: /* 0x18C1637E: the source row is used once more */
    rowBase = dst;
    {
        const uint32_t prod = static_cast<uint32_t>(rowUnits - units) * step;
        advance = PixelsOf(acc, prod);
        acc = AddLow16(acc, prod);
    }
    savedAdvance = advance;
    savedUnits = units;
    savedAcc = acc;
    savedStream = stream;
    goto Check;

VSkip: /* 0x18C162E8: skip one source row */
    if (units <= 0)
        units += rowUnits;
SkipLoop: /* 0x18C1630A */
    {
        const uint8_t c = *stream++;
        if (c > 1) {
            units -= 1;
            if (units > 0)
                goto SkipLoop;
            goto SkipEnd;
        }
    }
    {
        const uint8_t n = *stream++; /* 0x18C162FB */
        if (n == 0)
            return;
        units -= n;
        if (units > 0)
            goto SkipLoop;
    }
SkipEnd: /* 0x18C16314 */
    savedStream = stream;
    goto VStep;

Check: /* 0x18C163C2 */
    dst += 2 * advance;
    if (dst < ObjectDrawSlot0Globals::SurfaceLow())
        goto Left;
    if (dst >= ObjectDrawSlot0Globals::SurfaceHigh())
        return;
Loop: /* 0x18C163D9 */
    units -= 1;
    if (units < 0)
        goto RowStart;
    {
        const uint8_t c = *stream++;
        if (c == 0)
            goto Trans;
        if (c == 1)
            goto Shadow;
        acc += step;
        if (Negative(acc))
            goto Loop;
        do {
            *reinterpret_cast<uint16_t *>(dst) = row[c];
            dst += 2;
            acc -= 0x10000u;
        } while (!Negative(acc));
        goto Loop;
    }

Left: /* 0x18C16446: the row starts left of the surface; only the units are counted */
    for (;;) {
        units -= 1;
        if (units < 0)
            goto RowStart;
        const uint8_t c = *stream++;
        if (c > 1)
            continue;
        units += 1;
        const uint8_t n = *stream++;
        if (n == 0)
            return;
        units -= n;
        if (units < 0)
            goto RowEnter;
    }

Trans: /* 0x18C16456: transparent run of n units */
    units += 1;
    {
        const uint8_t n = *stream++;
        units -= n;
        if (units < 0)
            goto RowEnter;
        const uint32_t prod = static_cast<uint32_t>(n) * step;
        advance = PixelsOf(acc, prod);
        acc = AddLow16(acc, prod);
        dst += 2 * advance;
    }
    goto Loop;

Shadow: /* 0x18C16483: checkerboard run of n units */
    units += 1;
    {
        const uint8_t n = *stream++;
        if (n == 0)
            return;
        units -= n;
        const uint32_t prod = static_cast<uint32_t>(n) * step;
        int32_t count = PixelsOf(acc, prod);
        acc = AddLow16(acc, prod);
        uint8_t *end = dst + 2 * count;
        /* (ys & 1) * 2 against the pixel column parity (edi & 2) */
        const uint32_t parity = ((static_cast<uint32_t>(ys) << 1) & 2u) ^ (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst)) & 2u);
        if (parity != 0) {
            count -= 1;
            dst += 2;
        }
        while (count >= 8) {
            *reinterpret_cast<uint16_t *>(dst) = 0;
            *reinterpret_cast<uint16_t *>(dst + 4) = 0;
            *reinterpret_cast<uint16_t *>(dst + 8) = 0;
            *reinterpret_cast<uint16_t *>(dst + 12) = 0;
            count -= 8;
            dst += 16;
        }
        while (count >= 1) {
            *reinterpret_cast<uint16_t *>(dst) = 0;
            count -= 2;
            dst += 4;
        }
        dst = end;
    }
    goto Loop;
}

/* ---- the clipped blitter: the original's 0x18C16506 .. 0x18C168BC ---- */
void ObjectDrawSlot0::BlitClipped(const Blit &b)
{
    const uint16_t *row = b.row;
    const uint8_t *stream = b.stream;     /* esi */
    const uint32_t step = static_cast<uint32_t>(b.step);
    const int32_t pitch = ObjectDrawSlot0Globals::SurfacePitch();
    const int32_t rowBytes = ObjectDrawSlot0Globals::RowBytes();
    const int32_t rowUnits = b.units;
    int32_t units = 0;
    int32_t ys = b.ys;
    uint8_t *dst = nullptr;
    uint32_t acc = 0;
    uint32_t vAcc = 0;
    int32_t advance = 0;
    uint8_t *rowBase = nullptr;           /* [e28] */
    uint8_t *rowStart = nullptr;          /* [e40]: the first byte of the surface row */
    uint8_t *lo = nullptr;                /* [e44]: first byte of the row that may be written */
    uint8_t *hi = nullptr;                /* [e48]: behind-last byte */
    const uint8_t *savedStream = nullptr;
    int32_t savedAdvance = 0;
    int32_t savedUnits = 0;
    uint32_t savedAcc = 0;

    if (ys >= ObjectDrawSlot0Globals::ClipBottom())
        return;
    if (ys + b.t1 < 0)
        return;
    if (b.xs >= ObjectDrawSlot0Globals::ClipRight())
        return;
    if (b.xs + b.t0 < 0)
        return;
    rowStart = ObjectDrawSlot0Globals::SurfaceBase() + (ys - 1) * pitch;
    dst = rowStart + 2 * b.xs;
    rowBase = dst;
    savedStream = stream;
    savedAdvance = 0;
    savedUnits = rowUnits;
    vAcc = b.acc0;
    savedAcc = b.acc0;
    goto RowStartC;

RowStartC: /* 0x18C165EA */
    units = 0;
RowEnterC: /* 0x18C165EC */
    dst = rowBase;
    acc = b.acc0;
VStepC: /* 0x18C165FE */
    vAcc += step;
    if (Negative(vAcc))
        goto VSkipC;
    dst += pitch;
    rowStart += pitch;
    lo = rowStart;
    if (lo < ObjectDrawSlot0Globals::SurfaceLow())
        lo = ObjectDrawSlot0Globals::SurfaceLow();
    hi = lo + rowBytes;
    if (!(hi < ObjectDrawSlot0Globals::SurfaceHigh()))
        hi = ObjectDrawSlot0Globals::SurfaceHigh();
    ys += 1;
    units += rowUnits;
    vAcc -= 0x10000u;
    if (Negative(vAcc))
        goto OneC;
    vAcc -= step;
    stream = savedStream;
    advance = savedAdvance;
    rowBase = dst;
    units = savedUnits;
    acc = savedAcc;
    goto CheckC;

OneC: /* 0x18C16688 */
    rowBase = dst;
    {
        const uint32_t prod = static_cast<uint32_t>(rowUnits - units) * step;
        advance = PixelsOf(acc, prod);
        acc = AddLow16(acc, prod);
    }
    savedAdvance = advance;
    savedUnits = units;
    savedAcc = acc;
    savedStream = stream;
    goto CheckC;

VSkipC: /* 0x18C165B6 */
    if (units <= 0)
        units += rowUnits;
SkipLoopC: /* 0x18C165D8 */
    {
        const uint8_t c = *stream++;
        if (c > 1) {
            units -= 1;
            if (units > 0)
                goto SkipLoopC;
            goto SkipEndC;
        }
    }
    {
        const uint8_t n = *stream++; /* 0x18C165C9 */
        if (n == 0)
            return;
        units -= n;
        if (units > 0)
            goto SkipLoopC;
    }
SkipEndC: /* 0x18C165E2 */
    savedStream = stream;
    goto VStepC;

CheckC: /* 0x18C166CC */
    dst += 2 * advance;
    if (dst < ObjectDrawSlot0Globals::SurfaceLow() + rowBytes)
        goto LeftC;
    if (dst >= ObjectDrawSlot0Globals::SurfaceHigh())
        return;
UnitC: /* 0x18C166EF */
    units -= 1;
    if (units < 0)
        goto RowStartC;
    {
        const uint8_t c = *stream++;
        if (c == 0)
            goto TransC;
        if (c == 1)
            goto ShadowC;
        acc += step;
        if (Negative(acc))
            goto UnitC;
        /* each pixel is written only inside [lo, hi) */
        do {
            if (dst >= lo && dst < hi)
                *reinterpret_cast<uint16_t *>(dst) = row[c];
            dst += 2;
            acc -= 0x10000u;
        } while (!Negative(acc));
        goto UnitC;
    }

LeftC: /* 0x18C1678C: left of the surface row: only the units are counted, unless ys > 0 */
    if (ys > 0)
        goto UnitC;
    for (;;) {
        units -= 1;
        if (units < 0)
            goto RowStartC;
        const uint8_t c = *stream++;
        if (c > 1)
            continue;
        units += 1;
        const uint8_t n = *stream++;
        if (n == 0)
            return;
        units -= n;
        if (units < 0)
            goto RowEnterC;
    }

TransC: /* 0x18C167C8 */
    units += 1;
    {
        const uint8_t n = *stream++;
        units -= n;
        if (units < 0)
            goto RowEnterC;
        const uint32_t prod = static_cast<uint32_t>(n) * step;
        advance = PixelsOf(acc, prod);
        acc = AddLow16(acc, prod);
        dst += 2 * advance;
    }
    goto UnitC;

ShadowC: /* 0x18C167F5: checkerboard run of n units; the sign flips for every pixel */
    units += 1;
    {
        const uint8_t n = *stream++;
        if (n == 0)
            return;
        units -= n;
        int32_t sign = (reinterpret_cast<uintptr_t>(dst) & 2) != 0 ? 2 : -1;
        if ((ys & 1) != 0)
            sign = -sign;
        for (uint8_t unit = 0; unit < n; ++unit) {
            acc += step;
            while (!Negative(acc)) {
                sign = -sign;
                if (sign >= 0 && dst >= lo && dst < hi)
                    *reinterpret_cast<uint16_t *>(dst) = 0;
                dst += 2;
                acc -= 0x10000u;
            }
        }
    }
    goto UnitC;
}

/* ---- the three queues: list A at 0x18C168C3 (flag +0x16), list B at 0x18C16990 (flag +0x14), list C at 0x18C16A81 (+0x15) ---- */
void ObjectDrawSlot0::QueueA(Info *s, int32_t x, int32_t y)
{
    if (s->listAFlag == 0)
        return;
    const uint32_t index = s->listAFlag;
    uint16_t *p = ObjectDrawSlot0Globals::Record(index);
    s->listAFlag = 0;
    const int32_t xs = (x - ScaleRound(static_cast<int32_t>(p[2]) << 16)) >> 16;
    const int32_t ys = (y - ScaleRound(static_cast<int32_t>(p[3]) << 16)) >> 16;
    if (xs > ObjectDrawSlot0Globals::ClipRight() || ys > ObjectDrawSlot0Globals::ClipBottom())
        return;
    if (ObjectDrawSlot0Globals::ExtentTable()[p[0]] + xs < ObjectDrawSlot0Globals::ClipLeft())
        return;
    if (ObjectDrawSlot0Globals::ExtentTable()[p[1]] + ys < 0)
        return;
    const uint32_t n = ObjectDrawSlot0Globals::ListACount();
    int32_t *record = ObjectDrawSlot0Globals::ListARecord(n);
    record[0] = xs;
    record[1] = ys;
    record[2] = static_cast<int32_t>(index);
    ObjectDrawSlot0Globals::ListACount() = n + 1;
}

void ObjectDrawSlot0::QueueB(Info *s, int32_t x, int32_t y)
{
    if (s->listBFlag == 0)
        return;
    const uint32_t index = s->listBFlag;
    uint16_t *p = ObjectDrawSlot0Globals::Record(index);
    s->listBFlag = 0;
    const int32_t xs = (x - ScaleRound(static_cast<int32_t>(p[2]) << 16)) >> 16;
    const int32_t ys = (y - ScaleRound(static_cast<int32_t>(p[3]) << 16)) >> 16;
    if (xs > ObjectDrawSlot0Globals::ClipRight() || ys > ObjectDrawSlot0Globals::ClipBottom())
        return;
    if (ObjectDrawSlot0Globals::ExtentTable()[p[0]] + xs < ObjectDrawSlot0Globals::ClipLeft())
        return;
    if (ObjectDrawSlot0Globals::ExtentTable()[p[1]] + ys < 0)
        return;
    const uint32_t n = ObjectDrawSlot0Globals::ListBCount();
    int32_t *record = ObjectDrawSlot0Globals::ListBRecord(n);
    record[0] = xs;
    record[1] = ys;
    record[2] = p[0];
    record[3] = p[1];
    record[4] = static_cast<int32_t>(uintptr_t(p + 3)); /* the record pointer past the first three words */
    ObjectDrawSlot0Globals::ListBCount() = n + 1;
}

void ObjectDrawSlot0::QueueC(Info *s, int32_t x, int32_t y)
{
    if (s->listCFlag == 0)
        return;
    const uint32_t index = s->listCFlag;
    uint16_t *p = ObjectDrawSlot0Globals::Record(index);
    s->listCFlag = 0;
    const int32_t xs = (x - ScaleRound(static_cast<int32_t>(p[2]) << 16)) >> 16;
    const int32_t ys = (y - ScaleRound(static_cast<int32_t>(p[3]) << 16)) >> 16;
    if (xs > ObjectDrawSlot0Globals::ClipRight() || ys > ObjectDrawSlot0Globals::ClipBottom())
        return;
    if (ObjectDrawSlot0Globals::ExtentTable()[p[0]] + xs < ObjectDrawSlot0Globals::ClipLeft())
        return;
    if (ObjectDrawSlot0Globals::ExtentTable()[p[1]] + ys < 0)
        return;
    const uint32_t n = ObjectDrawSlot0Globals::ListCCount();
    int32_t *record = ObjectDrawSlot0Globals::ListCRecord(n);
    record[0] = xs;
    record[1] = ys;
    record[2] = p[0];
    record[3] = p[1];
    record[4] = static_cast<int32_t>(uintptr_t(p + 3));
    /* read again (18C16B4D): record 521 lies on the count itself */
    ObjectDrawSlot0Globals::ListCCount() = ObjectDrawSlot0Globals::ListCCount() + 1;
}

/* ---- the entry: 0x18C160A0 ---- */
uint8_t CC_CDECL ObjectDrawSlot0::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    Info *s = reinterpret_cast<Info *>(static_cast<uintptr_t>(info));
    if (s->data == 0)
        return 0;
    const uint8_t *stream = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->stream));
    s->stream = 0;
    if (stream != nullptr) {
        const uint8_t *data = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->data));
        const uint32_t palette = s->palette;
        memcpy(ObjectDrawSlot0Globals::ScratchRow(), data, 0x180);
        memcpy(ObjectDrawSlot0Globals::ScratchPalette(), ObjectDrawSlot0Globals::PaletteEntry(palette), 64);
        memcpy(ObjectDrawSlot0Globals::ScratchTable(), data + (palette + 8) * 64, 64);

        const uint8_t b0 = stream[0];
        const uint8_t b1 = stream[1];
        const uint8_t b2 = stream[2];
        const uint8_t b3 = stream[3];
        const int32_t xs = (x - ScaleRound(static_cast<int32_t>(b2) << 16)) >> 16;
        const int32_t ys = (y - ScaleRound(static_cast<int32_t>(b3) << 16)) >> 16;
        int32_t *extent = ObjectDrawSlot0Globals::ExtentTable();
        const int32_t t0 = extent[b0];
        const int32_t t1 = extent[b1];
        const bool rejected = xs > ObjectDrawSlot0Globals::ClipRight() || ys > ObjectDrawSlot0Globals::ClipBottom() ||
                              t0 + xs < ObjectDrawSlot0Globals::ClipLeft() || t1 + ys < 0;
        if (!rejected) {
            uint16_t *row = reinterpret_cast<uint16_t *>(ObjectDrawSlot0Globals::ScratchRow());
            PixelShade::Scale(&row, static_cast<int32_t>(shadeFactor));
            Blit blit;
            blit.row = row;
            blit.stream = stream + 8;
            blit.xs = xs;
            blit.ys = ys;
            blit.units = b0;
            blit.t0 = t0;
            blit.t1 = t1;
            blit.step = ObjectDrawSlot0Globals::PixelStep();
            blit.acc0 = ObjectDrawSlot0Globals::InitialAccumulator();
            if (xs < 0 || t0 + xs >= ObjectDrawSlot0Globals::ClipRight())
                BlitClipped(blit);
            else
                BlitUnclipped(blit);
        }
    }
    QueueA(s, x, y);
    QueueB(s, x, y);
    QueueC(s, x, y);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
