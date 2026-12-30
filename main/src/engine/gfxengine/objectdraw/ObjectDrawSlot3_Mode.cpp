/*
 * ObjectDrawSlot3_Mode.cpp - the info+0x5C mode draw of GfxEngine.dll 0x18C17350 (listing 18C17B42..18C191F0).
 *
 * Entry: the record info+0 (R1), the same 12-byte header as the first record (u16 cols index, u16 rows index,
 * u16 x and y offsets, 16.16 after round(word << 16 * OffsetScale)), then the RLE stream at rec+12.
 * The mode is the word info+0x5C (and 0xFFFF):
 *   mode 0       : one pass with the surface limits (18C18ACD): U form 18C18B96 or C form 18C18E3A, then Groups.
 *                  A failed first check jumps to 18C19952 (Group220), not to 18C191F1.
 *   mode 0xFFFF  : no draw, SecondDraw (18C1C8AC).
 *   other modes  : the scaled path (18C17BC5..18C18ACC): the first pass (U 18C17D58 or C 18C17FFC) with the
 *                  scaled rows, then the dithered pass (U 18C1843F or C 18C186F7), then SecondDraw.
 *                  Every failed check in the scaled setup exits to SecondDraw.
 * The U form has no window test; the C form tests every output pixel against rowMin..rowMax (the surface row).
 * Names are GUESSES; the offsets are the listing's own. The 0x18CB7Dxx/0x18CB7Exx spill globals are members of
 * Blit (not written); the stack slots [ebp+8], [ebp+0x18], [ebp+0x1C] (shadeFactor, queue, queueCount: the listing reuses the slots) are locals.
 *
 * Pass table (what each listing pass gets):
 *   pass            listing          clipMin            clipMax    yRowLimit   dither
 *   mode 0 U        18C18B96         SurfaceMin         SurfaceMax 0           no
 *   mode 0 C        18C18E3A         SurfaceMin         SurfaceMax 0           no
 *   scaled U/C 1    18C17D58/17FFC   bottom pointer     SurfaceMax bottom row  no
 *   scaled U/C 2    18C1843F/186F7   top pointer        bottom ptr Yt1 row     yes
 * GUESSES: "bottom pointer" = [ebp+8] after its clamps; "top pointer" = [ebp+0x1C] after its clamps.
 */
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "msvc6.h"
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

uint32_t Load32At(uint32_t address)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(address));
}

uint16_t Load16At(uint32_t address)
{
    return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(address));
}

uint16_t Load16(const uint8_t *address)
{
    return *reinterpret_cast<const uint16_t *>(address);
}

/* fild / fmul / fistp qword: the low dword, rounded with the FPU's current mode (the listing's OffsetScale products) */
int32_t ScaleRound(int32_t value, const float &scale)
{
    int64_t rounded;
    __asm__ __volatile__("fildl %1\n\tfmuls %2\n\tfistpll %0" : "=m"(rounded) : "m"(value), "m"(scale));
    return (int32_t)rounded;
}

/* fld / fmul / fistp qword of two floats (listing 18C17BD1: OffsetScale * 0x18C33860) */
int32_t RoundProduct(const float &a, const float &b)
{
    int64_t rounded;
    __asm__ __volatile__("flds %1\n\tfmuls %2\n\tfistpll %0" : "=m"(rounded) : "m"(a), "m"(b));
    return (int32_t)rounded;
}

/* 0x18C33860: the float that scales the row count of the mode draw (name is a GUESS) */
const float &ModeRowScale()
{
    return constants::kRowScale;
}

/* the pass checks of the listing (17D59.., 17FFC.., 18B96.., 18E3A.., 1843F.., 186F7..): a pass that fails them is
 * not drawn (the listing jumps over its pushal block). The C form also checks the x range. */
bool PassVisible(int32_t left, int32_t top, int32_t width, int32_t height, bool clipped)
{
    if (top >= ObjectDrawGlobals::ClipBottom())
        return false;
    if (Add32(top, height) < 0)
        return false;
    if (clipped && (left >= ObjectDrawGlobals::ClipRight() || Add32(left, width) < 0))
        return false;
    return true;
}

/* sets up one record draw and runs the blitter (the common part of every pass of the listing) */
void RunPass(const uint8_t *stream, const uint16_t *row, int32_t top, int32_t left, int32_t width, int32_t height,
             uint16_t w0, bool clipped, bool dither, int32_t clipMin, int32_t clipMax, int32_t yRowLimit)
{
    if (!PassVisible(left, top, width, height, clipped))
        return;
    ObjectDrawSlot3::Blit b = {};
    b.clipped = clipped;
    b.dither = dither;
    b.rowBuf = const_cast<uint16_t *>(row);
    b.srcCols = w0;
    b.step = *ObjectDrawGlobals::Step();
    b.fracStart = ObjectDrawGlobals::FracStart();
    b.pitch = ObjectDrawGlobals::Pitch();
    b.rowBytes = ObjectDrawGlobals::RowBytes();
    b.clipMin = clipMin;
    b.clipMax = clipMax;
    b.yRow = top;
    b.yRowLimit = yRowLimit;
    b.cols = w0;
    b.rowBase = ObjectDrawGlobals::SurfaceBase() + (uint32_t)(top - 1) * (uint32_t)b.pitch;
    b.dst = b.rowBase + (uint32_t)left * 2;
    b.savedDst = b.dst;
    b.in = stream;
    b.savedIn = stream;
    b.savedRowOfs = 0;
    b.savedCols = w0;
    b.savedAccOfs = b.fracStart;
    b.savedAcc = b.fracStart;
    b.Execute();
}

} /* namespace */

/* the listing's 18C17B4D.. setup and the three branches (mode 0, mode 0xFFFF, the scaled path) */
ObjectDrawSlot3::ModeExit ObjectDrawSlot3::DrawModeRecords(uint32_t info, int32_t x, int32_t y, const uint16_t *row,
                                                          GroupFrame &frame)
{
    /* the info+0 record; when it is missing, the info+0x58 one (18C173C4 je 18C17B4A, ebx = [ebp-8] = info+0x58) */
    uint32_t rec1 = drawobjects::ObjectRecord::FromWord(info)->stream;
    if (rec1 == 0)
        rec1 = drawobjects::ObjectRecord::FromWord(info)->firstStream;
    if (rec1 == 0)
        return ModeExit::SecondDraw;                                  /* 18C17B4F je 18C1C8AC */
    const uint8_t *rec = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(rec1));
    const uint16_t w0 = Load16(rec);                                  /* cols index */
    const uint16_t w1 = Load16(rec + 2);                              /* rows index */
    const int32_t xOff = ScaleRound((int32_t)((uint32_t)Load16(rec + 4) << 16), ObjectDrawGlobals::OffsetScale());
    const int32_t yOff = ScaleRound((int32_t)((uint32_t)Load16(rec + 6) << 16), ObjectDrawGlobals::OffsetScale());
    const int32_t left16 = Add32(x, -xOff);                           /* [ebp-0x10] */
    const int32_t top16 = Add32(y, -yOff);                            /* [ebp-0x14] before the scaled path */
    const uint8_t *stream = rec + 12;
    /* what the record groups read from this draw's stack slots (ebp-0x34, -0x2C, -0x10, -0x14) */
    frame.w0 = w0;
    frame.w1 = w1;
    frame.left16 = left16;
    frame.top16 = top16;
    const uint32_t mode = static_cast<uint16_t>(drawobjects::ObjectRecord::FromWord(info)->mode);                      /* 18C1736F and 0xFFFF (prologue) */
    int32_t *sizes = ObjectDrawGlobals::Sizes();

    if (mode == 0) {
        /* 18C18ACD: the surface limits, no scaling */
        const int32_t left = left16 >> 16;
        frame.left = left; /* ebp-0x30: stored before the first test, the later groups read it (18C18AD8) */
        if (left > ObjectDrawGlobals::ClipRight())
            return ModeExit::Group220;                                /* 18C18ADB jg 18C19952 */
        const int32_t top = top16 >> 16;
        frame.top = top;   /* ebp-0xC (18C18AEC) */
        if (top > ObjectDrawGlobals::ClipBottom())
            return ModeExit::Group220;                                /* 18C18AEF jg 18C19952 */
        const int32_t width = sizes[w0];
        if (Add32(left, width) < ObjectDrawGlobals::ClipLeft())
            return ModeExit::Group220;                                /* 18C18B04 jl 18C19952 */
        const int32_t height = sizes[w1];
        if (Add32(top, height) < 0)
            return ModeExit::Group220;                                /* 18C18B0F js 18C19952 */
        /* 18C18B79: C form when left < 0 or left + width >= ClipRight */
        const bool clipped = left < 0 || Add32(left, width) >= ObjectDrawGlobals::ClipRight();
        RunPass(stream, row, top, left, width, height, w0, clipped, false,
                ObjectDrawGlobals::SurfaceMin(), ObjectDrawGlobals::SurfaceMax(), 0);
        return ModeExit::Groups;                                      /* 18C18E35 jmp 18C191F1 */
    }

    if (mode == 0xFFFF)
        return ModeExit::SecondDraw;                                  /* 18C17BC5 cmp edi,0xffff je 18C1C8AC */

    /* the scaled path (18C17BD1..18C17C92): the rows are scaled by the mode */
    const float &scale = ObjectDrawGlobals::OffsetScale();
    const int32_t a = RoundProduct(scale, ModeRowScale());            /* esi: round(OffsetScale * 0x18C33860) */
    const int32_t top = top16 >> 16;                                  /* edi (18C17BE7 region): top row */
    const int32_t b = ScaleRound((int32_t)w1, scale);                  /* ecx: round(OffsetScale * rows index) */
    const uint32_t product = (uint32_t)b * mode;                      /* imul ecx,[ebp-0x30] (low 32 bits) */
    const uint64_t wide = (uint64_t)0x80008001u * product;            /* mul ecx: edx:eax */
    const int32_t heightScaled = (int32_t)(uint32_t)(wide >> 47);     /* hi dword >> 15 */

    int32_t yBottom = Add32(top, heightScaled);                       /* [ebp+0x18] before its clamps */
    int32_t yTopRow = Add32(yBottom, -a);                             /* [ebp-0x14] before its clamps */

    const uint32_t pitch = (uint32_t)ObjectDrawGlobals::Pitch();
    uint32_t topPtr = ((uint32_t)yTopRow - 1u) * pitch + (uint32_t)ObjectDrawGlobals::RowBytes()
                      + ObjectDrawGlobals::SurfaceBase();              /* eax at 18C17C2F */
    uint32_t botPtr = topPtr + (uint32_t)a * pitch;                    /* ecx at 18C17C35 */

    /* the clamps of the listing (unsigned compares, both applied in turn) */
    const uint32_t surfMin = (uint32_t)ObjectDrawGlobals::SurfaceMin();
    const uint32_t surfMax = (uint32_t)ObjectDrawGlobals::SurfaceMax();
    if (topPtr < surfMin) {                                           /* 18C17C3F jae 18C17C4D */
        topPtr = surfMin;
        yTopRow = 0;
    }
    if (topPtr > surfMax) {                                           /* 18C17C4D jbe 18C17C63 */
        topPtr = surfMax;
        yTopRow = ObjectDrawGlobals::ClipBottom() - 1;
    }
    if (botPtr < surfMin) {                                           /* 18C17C63 jae 18C17C73 */
        botPtr = surfMin;
        yBottom = 0;
    }
    if (botPtr > surfMax) {                                           /* 18C17C73 jbe 18C17C84 */
        botPtr = surfMax;
        yBottom = ObjectDrawGlobals::ClipBottom() - 1;
    }

    const int32_t left = left16 >> 16;                                /* [ebp-0x30] = left */
    if (left > ObjectDrawGlobals::ClipRight())
        return ModeExit::SecondDraw;                                  /* 18C17C95 jg 18C1C8AC */
    if (top > ObjectDrawGlobals::ClipBottom())
        return ModeExit::SecondDraw;                                  /* 18C17CA1 jg 18C1C8AC */
    const int32_t width = sizes[w0];
    if (Add32(left, width) < ObjectDrawGlobals::ClipLeft())
        return ModeExit::SecondDraw;                                  /* 18C17CBD jl 18C1C8AC */
    const int32_t height = sizes[w1];
    if (Add32(top, height) < 0)
        return ModeExit::SecondDraw;                                  /* 18C17CCB js 18C1C8AC */

    /* the first pass (18C17D3A): C form when left < 0 or left + width >= ClipRight */
    const bool clipped = left < 0 || Add32(left, width) >= ObjectDrawGlobals::ClipRight();
    RunPass(stream, row, top, left, width, height, w0, clipped, false,
            (int32_t)botPtr, (int32_t)surfMax, yBottom);

    /* the dithered pass (18C183B3 .. 18C18421): the same record again, with the top pointer and the Yt1 row limit */
    RunPass(stream, row, top, left, width, height, w0, clipped, true,
            (int32_t)topPtr, (int32_t)botPtr, yTopRow);
    return ModeExit::SecondDraw;                                      /* 18C186F2 / 18C18AC8 jmp 18C1C8AC */
}

} /* namespace engine::gfxengine::objectdraw */
