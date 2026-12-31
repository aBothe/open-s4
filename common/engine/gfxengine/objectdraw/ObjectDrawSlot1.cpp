/*
 * ObjectDrawSlot1.cpp - the software object draw of GfxEngine.dll at 0x18C1D060 (see ObjectDrawSlot1.hpp).
 *
 * What it does (the stream format is read from the listing; names are GUESSES):
 *   The record's stream pointer p (+0) is cleared, and the row buffer (+4) is scaled by PixelShade::Scale with shadeFactor.
 *   The first draw reads a 12-byte header at p: u16 A (source row length, and the index of the width table), u16 B
 *   (the index of the height table), u16 X and Y (16.16 offsets, multiplied by the zoom), u8 flags (0x10: half size),
 *   then the codes from p+12. A code c >= 2 is one source pixel, the 256-pixel row entry c; code 0 n skips n source
 *   pixels (transparent); code 1 n writes n source pixels as a checkerboard of 0 pixels (a shadow). A zero count ends
 *   the draw when the row is skipped (0 0 and 1 0) or when it is drawn with code 1 (1 0); a drawn 0 0 is an empty
 *   run. The horizontal phase and the
 *   vertical accumulator are 16.16; a source row is drawn in one or more output rows as the accumulator allows.
 *   The second draw uses the table at 0x18C7631C[flag] (the record's flag, which is cleared) with the same header
 *   and codes, the second palette 0x18C76758 and no half size.
 *
 * The listing has four pixel loops: a fast one (no clip window) and a clipped one, each for the scaled, the unscaled
 * and the second draw. The fast loop is the same code for all three; the clipped one adds the window tests.
 */
#include <stdint.h>
#include "engine/gfxengine/PixelShade.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1Globals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

typedef ObjectDrawSlot1Globals G;

inline uint8_t Load8(uint32_t address) { return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(address)); }
inline uint16_t Load16(uint32_t address) { return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(address)); }
inline void Store16(uint32_t address, uint16_t value) { *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(address)) = value; }

/* add/sub with the flag of the listing's jl after it: the sign of the exact result, the variable keeps the wrapped one */
inline bool AddIsNegative(int32_t &value, int32_t delta)
{
    const int64_t exact = (int64_t)value + delta;
    value = (int32_t)(uint32_t)exact;
    return exact < 0;
}

inline bool SubIsNegative(int32_t &value, int32_t delta)
{
    const int64_t exact = (int64_t)value - delta;
    value = (int32_t)(uint32_t)exact;
    return exact < 0;
}

/* cmp edi,[lo]; jl ... ; cmp edi,[hi]; jge ...: the write goes only into [lo, hi) (signed compares) */
inline bool InWindow(uint32_t address, uint32_t lo, uint32_t hi)
{
    return (int32_t)address >= (int32_t)lo && (int32_t)address < (int32_t)hi;
}

/* the low 16 bits of ecx get the low 16 bits of the sum (add cx, ax), the high ones stay */
inline int32_t AddLow16(int32_t value, uint32_t addend)
{
    return (int32_t)(((uint32_t)value & 0xFFFF0000u) | (uint16_t)((uint32_t)value + addend));
}

/* fild value; fmul scale; fistp qword: the rounding of the FPU, and the low dword the listing takes */
inline int32_t ScaleRound(int32_t value, float scale)
{
    /* fild value; fmul scale; fistp qword: the product rounded to float (24 bits, truncation); fistp rounds by the current mode; the low dword is taken */
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(scale));
    return static_cast<int32_t>(__builtin_llrint(static_cast<double>(product)));
}

/* the x offset (or y) of a header: (x - round(offset * zoom)) >> 16, as the listing computes it */
inline int32_t Position(int32_t origin, uint16_t offset, float zoom)
{
    const int32_t scaled = ScaleRound((int32_t)((uint32_t)offset << 16), zoom);
    return (int32_t)((uint32_t)origin - (uint32_t)scaled) >> 16;
}

} /* namespace */

template <bool kClip>
void ObjectDrawSlot1::RunRows(const Job &job)
{
    const int32_t pitch = G::SurfacePitch();
    const int32_t lo = G::SurfaceLow();
    const int32_t hi = G::SurfaceHigh();
    const int32_t clipWidth = G::SurfaceClipWidth();
    const int32_t phase0 = G::Phase0();
    const int32_t step = job.step;
    const int32_t rowLen = job.rowLen;
    const uint32_t palette = job.palette;

    /* the checks at the start of the loop (1d1fa, 1d49d) */
    if (job.sy >= G::ClipBottom())
        return;
    if ((int64_t)job.sy + job.height < 0)
        return;
    if (kClip) {
        if (job.sx >= G::ClipRight())
            return;
        if ((int64_t)job.sx + job.width < 0)
            return;
    }

    /* the setup: the first destination byte is row sy-1, column sx (the row loop counts up from there) */
    int32_t sy = job.sy;
    const uint32_t row0 = G::SurfaceBase() + (uint32_t)(sy - 1) * (uint32_t)pitch;
    uint32_t row40 = row0;                                  /* kClip: the start of the current row */
    uint32_t rowDst = row0 + (uint32_t)job.sx * 2u;          /* the destination of the current output row */
    uint32_t dst = rowDst;
    uint32_t stream = job.stream;                           /* the code pointer */
    uint32_t streamOfRow = job.stream;                      /* the code pointer at the start of the source row */
    int32_t vacc = phase0;                                  /* the vertical accumulator */
    int32_t savedEbx = rowLen;
    int32_t savedEcx = phase0;
    int32_t carry = 0;                                      /* the horizontal advance of the replayed source row */
    uint32_t window44 = 0, window48 = 0;                    /* kClip: the window of the current row */

    int32_t ebx = 0;      /* the source pixels left in the current source row */
    int32_t ecx = 0;      /* the horizontal phase, 16.16 */
    int32_t edx = 0;      /* the count of output pixels, or the vertical accumulator */
    uint32_t code = 0;    /* the code byte */
    int32_t count = 0;    /* the count byte of a run */

    Step next = Step::RowStart;
    for (;;) {
        switch (next) {
        case Step::RowStart: /* 1d2b3 / 1d581 */
            ebx = 0;
            next = Step::RowKeep;
            break;

        case Step::RowKeep: /* 1d2b5 / 1d583 */
            dst = rowDst;
            ecx = phase0;
            edx = vacc;
            next = Step::Adds;
            break;

        case Step::Adds: /* 1d2c7 / 1d595: the vertical accumulator takes one step */
            next = AddIsNegative(edx, step) ? Step::SkipRow : Step::OutRow;
            break;

        case Step::SkipRow: /* 1d27f / 1d54d: the source row is not drawn */
            vacc = edx;
            if (ebx <= 0)
                ebx += rowLen;
            next = Step::Code;
            break;

        case Step::Code: /* 1d2a1 / 1d56f */
            code = Load8(stream);
            stream++;
            if (code <= 1) {
                next = Step::SkipCount;
                break;
            }
            ebx--;
            next = (ebx > 0) ? Step::Code : Step::SkipEnd;
            break;

        case Step::SkipCount: /* 1d292 / 1d560 */
            count = Load8(stream);
            stream++;
            if (count == 0) {
                next = Step::Done;
                break;
            }
            ebx -= count;
            next = (ebx <= 0) ? Step::SkipEnd : Step::Code;
            break;

        case Step::SkipEnd: /* 1d2ab / 1d579 */
            streamOfRow = stream;
            next = Step::Adds;
            break;

        case Step::OutRow: /* 1d2cf / 1d59d: one more output row from the same source row */
            dst += (uint32_t)pitch;
            if (kClip) {
                row40 += (uint32_t)pitch;
                int32_t left = (int32_t)row40;
                if (left < lo)
                    left = lo;
                window44 = (uint32_t)left;
                int32_t right = (int32_t)(window44 + (uint32_t)clipWidth);
                if (!(right < hi))
                    right = hi;
                window48 = (uint32_t)right;
            }
            sy++;
            ebx += rowLen;
            if (SubIsNegative(edx, 0x10000)) {
                next = Step::Partial;
                break;
            }
            edx = (int32_t)((uint32_t)edx - (uint32_t)step);
            stream = streamOfRow;
            vacc = edx;
            edx = carry;
            rowDst = dst;
            ebx = savedEbx;
            ecx = savedEcx;
            next = Step::Emit;
            break;

        case Step::Partial: /* 1d315 / 1d61f: the source row ends inside this output row */
            vacc = edx;
            rowDst = dst;
            {
                const uint32_t product = (uint32_t)(rowLen - ebx) * (uint32_t)step;
                edx = (int32_t)(((uint32_t)ecx + 0x10000u + product) >> 16);
                ecx = AddLow16(ecx, product);
            }
            carry = edx;
            savedEbx = ebx;
            savedEcx = ecx;
            streamOfRow = stream;
            next = Step::Emit;
            break;

        case Step::Emit: /* 1d359 / 1d663: the output pointer advances by edx pixels */
            dst += (uint32_t)edx * 2u;
            if (kClip) {
                if ((int32_t)dst < (int32_t)((uint32_t)lo + (uint32_t)clipWidth)) {
                    next = Step::LeftWin;
                    break;
                }
            } else if ((int32_t)dst < lo) {
                next = Step::LeftSkip;
                break;
            }
            next = ((int32_t)dst >= hi) ? Step::Done : Step::Code2;
            break;

        case Step::LeftSkip: /* 1d3dd / 1d74f: codes are read without drawing */
            ebx--;
            if (ebx < 0) {
                next = Step::RowStart;
                break;
            }
            code = Load8(stream);
            stream++;
            if (code <= 1)
                next = Step::Left01;
            break;

        case Step::Left01: /* 1d3c9 / 1d73b */
            ebx++;
            count = Load8(stream);
            stream++;
            if (count == 0) {
                next = Step::Done;
                break;
            }
            ebx -= count;
            next = (ebx < 0) ? Step::RowKeep : Step::LeftSkip;
            break;

        case Step::LeftWin: /* 1d723: left of the window; the first row draws, the others skip */
            next = (sy > 0) ? Step::Code2 : Step::LeftSkip;
            break;

        case Step::Code2: /* 1d370 / 1d686 */
            ebx--;
            if (ebx < 0) {
                next = Step::RowStart;
                break;
            }
            code = Load8(stream);
            stream++;
            if (code == 0)
                next = Step::Trans;
            else if (code == 1)
                next = Step::Shadow;
            else
                next = Step::Pixel;
            break;

        case Step::Pixel: /* 1d384 / 1d69e: one palette pixel, repeated while the phase lasts */
            if (AddIsNegative(ecx, step)) {
                next = Step::Code2;
                break;
            }
            do {
                const uint16_t pixel = Load16(palette + code * 2u);
                if (!kClip || InWindow(dst, window44, window48))
                    Store16(dst, pixel);
                dst += 2u;
            } while (!SubIsNegative(ecx, 0x10000));
            next = Step::Code2;
            break;

        case Step::Trans: /* 1d3ed / 1d75f: a transparent run of count source pixels */
            ebx++;
            count = Load8(stream);
            stream++;
            ebx -= count;
            if (ebx < 0) {
                next = Step::RowKeep;
                break;
            }
            {
                const uint32_t product = (uint32_t)count * (uint32_t)step;
                edx = (int32_t)(((uint32_t)ecx + 0x10000u + product) >> 16);
                ecx = AddLow16(ecx, product);
                dst += (uint32_t)edx * 2u;
            }
            code = 0;
            next = Step::Code2;
            break;

        case Step::Shadow: /* 1d41a / 1d78c: a run of count source pixels drawn as zero pixels in a checkerboard */
            ebx++;
            count = Load8(stream);
            stream++;
            if (count == 0) {
                next = Step::Done;
                break;
            }
            ebx -= count;
            if (!kClip) {
                const uint32_t product = (uint32_t)count * (uint32_t)step;
                const uint32_t total = (uint32_t)ecx + 0x10000u + product;
                int32_t pixels = (int32_t)(total >> 16);
                ecx = AddLow16(ecx, product);
                const uint32_t end = dst + (uint32_t)pixels * 2u;
                const int32_t parity = ((sy & 1) << 1) ^ (int32_t)(dst & 2u);
                if (parity != 0) {
                    pixels -= 1;
                    dst += 2u;
                }
                while (pixels >= 8) {
                    Store16(dst, 0);
                    Store16(dst + 4u, 0);
                    Store16(dst + 8u, 0);
                    Store16(dst + 0xCu, 0);
                    dst += 0x10u;
                    pixels -= 8;
                }
                for (;;) {
                    pixels--;
                    if (pixels < 0)
                        break;
                    Store16(dst, 0);
                    pixels--;
                    dst += 4u;
                }
                dst = end;
            } else {
                int32_t sign = ((dst & 2u) != 0) ? 2 : -1;
                if ((sy & 1) != 0)
                    sign = -sign;
                for (int32_t i = count; i > 0; --i) {
                    if (AddIsNegative(ecx, step))
                        continue;
                    do {
                        sign = -sign;
                        if (sign >= 0 && InWindow(dst, window44, window48))
                            Store16(dst, 0);
                        dst += 2u;
                    } while (!SubIsNegative(ecx, 0x10000));
                }
            }
            code = 0;
            next = Step::Code2;
            break;

        case Step::Done:
        default:
            return;
        }
    }
}

void ObjectDrawSlot1::DrawFirst(uint32_t stream, int32_t x, int32_t y, const Record *rec)
{
    const uint16_t a = Load16(stream);
    const uint16_t b = Load16(stream + 2u);
    const uint16_t offsetX = Load16(stream + 4u);
    const uint16_t offsetY = Load16(stream + 6u);
    const bool scaled = (Load8(stream + 8u) & 0x10) != 0;

    /* a half-size draw multiplies the zoom by ZoomHalf (rounded to float, as the listing stores it) */
    const float zoom = G::ZoomScale();
    const float usedZoom = scaled ? zoom * G::ZoomHalf() : zoom;

    const int32_t sx = Position(x, offsetX, usedZoom);
    const int32_t sy = Position(y, offsetY, usedZoom);
    int32_t width = G::TableAt(a);
    int32_t height = G::TableAt(b);
    int32_t step = G::StepValue();
    if (scaled) {
        width >>= 1;
        height >>= 1;
        step >>= 1;
    }

    /* the checks of the head (1d135 .. 1d16d) */
    if (sx > G::ClipRight())
        return;
    if (sy > G::ClipBottom())
        return;
    if (width + sx < G::ClipLeft())
        return;
    if ((int32_t)((uint32_t)height + (uint32_t)sy) < 0)
        return;

    Job job;
    job.sy = sy;
    job.rowLen = a;
    job.height = height;
    job.width = width;
    job.sx = sx;
    job.step = step;
    job.stream = stream + 12u;
    job.palette = rec->row;
    if (sx < 0 || (int64_t)width + sx >= G::ClipRight())
        RunRows<true>(job);
    else
        RunRows<false>(job);
}

void ObjectDrawSlot1::DrawSecond(int32_t x, int32_t y, Record *rec)
{
    if (rec->flag == 0)
        return;
    const uint32_t palette = G::SecondPalette();
    if (palette == 0)
        return;
    const uint32_t stream = G::FlagTable(rec->flag);
    rec->flag = 0;

    const uint16_t a = Load16(stream);
    const uint16_t b = Load16(stream + 2u);
    const uint16_t offsetX = Load16(stream + 4u);
    const uint16_t offsetY = Load16(stream + 6u);

    const float zoom = G::ZoomScale();
    const int32_t sx = Position(x, offsetX, zoom);
    const int32_t sy = Position(y, offsetY, zoom);
    const int32_t width = G::TableAt(a);
    const int32_t height = G::TableAt(b);
    const int32_t step = G::StepValue();

    /* the checks of the head (1e05d .. 1e093) */
    if (sx > G::ClipRight())
        return;
    if (sy > G::ClipBottom())
        return;
    if (width + sx < G::ClipLeft())
        return;
    if ((int32_t)((uint32_t)height + (uint32_t)sy) < 0)
        return;

    Job job;
    job.sy = sy;
    job.rowLen = a;
    job.height = height;
    job.width = width;
    job.sx = sx;
    job.step = step;
    job.stream = stream + 12u;
    job.palette = palette;
    if (sx < 0 || (int64_t)width + sx >= G::ClipRight())
        RunRows<true>(job);
    else
        RunRows<false>(job);
}

uint8_t CC_CDECL ObjectDrawSlot1::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    Record *rec = reinterpret_cast<Record *>(static_cast<uintptr_t>(info));
    if (rec->row == 0)
        return 0;
    PixelShade::Scale(reinterpret_cast<uint16_t **>(&rec->row), static_cast<int32_t>(shadeFactor));

    const uint32_t stream = rec->stream;
    rec->stream = 0;
    if (stream != 0)
        DrawFirst(stream, x, y, rec);
    DrawSecond(x, y, rec);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
