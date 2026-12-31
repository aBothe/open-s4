/*
 * ObjectDrawCacheEntry.cpp - GfxEngine.dll 0x18C0AC40 (cdecl, eleven stack arguments, no result). Listing:
 * scratchpad lst\18c0ac40.asm (nops removed). The names are GUESSES; the branches keep the listing's labels (the goto
 * labels are the addresses).
 *
 * Flow:
 *  - FindKey(key) on the cache manager of the device (device + 0x6FC): found -> Append only (0x18C0B595).
 *  - not found: scaled = OffsetScale < PictureSizeLimit (C0 of the compare, unordered included). When scaled and
 *    flags & 0x40 the width and height are round(cols * OffsetScale) + 1 and round(rows * OffsetScale) + 1, else
 *    cols and rows. AddEntry; when it fails: Flush and AddEntry again.
 *  - LockSurface0(&pitch, &surface); dst = surface + 2 * ((pitch * outY - sign) / 2 + outX) (sign = cdq, the sar 1
 *    rounds toward zero).
 *  - picture pass (scaled and flags & 0x40, 0x18C0AD5C): the scaled blitter (0x18C0ADBA..0x18C0B156).
 *  - raw pass (0x18C0B15C): the zero and 0x7000 blitter (0x18C0B197..0x18C0B562).
 *  - UnlockSurface0; the key goes to 0x820 + keyCount * 4 (the key table of FindKey); Append with index keyCount - 1.
 *
 * Signed compares after add, sub and dec use the exact sign of the result (jl = SF != OF, which is the sign of the
 * exact value); cmp uses the exact difference. The x87 sequences are the listing's fild, fmul, fistp: each FPU step is
 * rounded to float (24 bits, truncation: the mode of the drawing code), and fistp rounds by the current mode.
 */
#include <stdint.h>
#include <string.h>
#include "msvc6.h"
#include "engine/gfxengine/GfxPictureManager.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/GfxSpriteAtlas.hpp"
#include "engine/gfxengine/opengl/GlContext.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i32 = int32_t;
using i64 = int64_t;

/* memory of the listing, by address (the blitters write through the addresses the listing computes) */
u8 Rd8(u32 address)
{
    return *reinterpret_cast<const u8 *>(static_cast<uintptr_t>(address));
}

u16 Rd16(u32 address)
{
    return *reinterpret_cast<const u16 *>(static_cast<uintptr_t>(address));
}

void Wr16(u32 address, u16 value)
{
    *reinterpret_cast<u16 *>(static_cast<uintptr_t>(address)) = value;
}

void Wr32(u32 address, u32 value)
{
    *reinterpret_cast<u32 *>(static_cast<uintptr_t>(address)) = value;
}

/* the dword of a float argument (the listing pushes the bits) */
u32 FloatBits(float value)
{
    u32 bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* fild dword v; fmul dword factor; fistp qword: the product is rounded to float (24 bits, truncation: the FPU's mode),
 * then rounded to an integer; the low dword */
u32 ScaledRounded(i32 value, float factor)
{
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(factor));
    return static_cast<u32>(__builtin_llrint(static_cast<double>(product)));
}

/* the cache manager of the current device: the pointer at +0x6FC (pictureManagers[0]) */
GfxCacheManager *CurrentCache()
{
    return GfxDevice::Current()->pictureManagers[0];
}

/* 0x18C0AC40 + the Append: the record of the entry (argument 3 is 0, argument 5 is the index) */
void AppendRecord(u32 recordKey, float x, float y, i32 index, u8 entryFlag, u8 drawFlags, u8 recordFlag)
{
    engine::gfxengine::S4R_GfxRecordTable_Append(recordKey, FloatBits(x), FloatBits(y), 0, static_cast<u8>(index), entryFlag,
                           static_cast<u8>(drawFlags | 0x10u), recordFlag);
}

/* the scaled pass (listing 0x18C0ADBA..0x18C0B156, pushal..popal). The registers of the listing are locals here; the
 * original also keeps the arguments and the per-row state in globals (0x18C40E44..0x18C65D48); locals here. */
void ScaledPass(u32 dstStart, const u16 *sourceRow, const u8 *stream, u32 pitch, i32 cols, i32 pictureWidth,
                i32 pictureHeight, i32 step)
{
    u32 eax = 0, ebx = 0, ecx = 0, edx = 0, edi = 0, esi = 0, count = 0;
    u32 spanEnd = 0, pixel = 0;
    i64 sum = 0;
    const u32 rowPtr = static_cast<u32>(reinterpret_cast<uintptr_t>(sourceRow));
    i32 row = 0, savedCols = 0, acc = 0, savedAcc = 0;
    u32 rowDst = 0, rowStream = 0, rowPixels = 0;

    /* 0x18C0ADBA: the row must be below ClipBottom and its bottom must not be above 0 */
    ebx = static_cast<u32>(row);
    if (static_cast<i32>(ebx) >= ObjectDrawGlobals::ClipBottom())
        return;
    sum = static_cast<i64>(static_cast<i32>(ebx)) + static_cast<i64>(pictureHeight);
    ebx = static_cast<u32>(sum);
    if (sum < 0)
        return;

    /* 0x18C0ADDF..0x18C0AE43 */
    edi = dstStart;
    esi = static_cast<u32>(reinterpret_cast<uintptr_t>(stream));
    edx = 0;
    eax = static_cast<u32>(row) - 1u;
    eax = eax * pitch;
    edi += eax;
    rowDst = edi;
    rowStream = esi;
    rowPixels = 0;
    eax = 0;
    ebx = static_cast<u32>(cols);
    savedCols = static_cast<i32>(ebx);
    ecx = static_cast<u32>(ObjectDrawGlobals::FracStart());
    acc = static_cast<i32>(ecx);
    savedAcc = static_cast<i32>(ecx);
    /* jmp 0x18C0AE74 */
    goto ae74;

ae78:
    /* 0x18C0AE78: the row is cleared to its end */
    edx = rowDst - edi;
    count = static_cast<u32>(pictureWidth) << 1;
    sum = static_cast<i64>(static_cast<i32>(edx)) + static_cast<i64>(static_cast<i32>(count));
    edx += count;
    if (sum <= 0)
        goto aec8;
    edx >>= 1;
    if (static_cast<i32>(edx) < 8)
        goto aebd;
    while (static_cast<i32>(edx) >= 8) {
        Wr32(edi, 0);
        Wr32(edi + 4, 0);
        Wr32(edi + 8, 0);
        Wr32(edi + 12, 0);
        edx -= 8;
        edi += 0x10;
    }
    if (edx == 0)
        goto aec8;
aebd:
    do {
        Wr16(edi, 0);
        edi += 2;
        edx -= 1;
    } while (static_cast<i32>(edx) > 0);
    goto aec8;      /* ebx is kept: ae74 is not on this path */

ae74:
    /* 0x18C0AE74: xor ebx, ebx */
    ebx = 0;

aec8:
    /* 0x18C0AEC8 */
    edi = rowDst;
    edx = static_cast<u32>(acc);
    ecx = static_cast<u32>(ObjectDrawGlobals::FracStart());   /* 0x18C0AEDA */

aee6:
    /* 0x18C0AEE6: acc += step; a negative sum starts the next source column */
    sum = static_cast<i64>(static_cast<i32>(edx)) + static_cast<i64>(step);
    edx += static_cast<u32>(step);
    if (sum < 0)
        goto ae40;

    /* 0x18C0AEF2: the row ends: the next row, the acc drops by one pixel */
    edi += pitch;
    row += 1;
    ebx += static_cast<u32>(cols);
    sum = static_cast<i64>(static_cast<i32>(edx)) - 0x10000;
    edx -= 0x10000u;
    if (sum < 0)
        goto af38;
    edx -= static_cast<u32>(step);
    esi = rowStream;
    acc = static_cast<i32>(edx);
    edx = rowPixels;
    rowDst = edi;
    ebx = static_cast<u32>(savedCols);
    ecx = static_cast<u32>(savedAcc);
    goto af7c;

af38:
    /* 0x18C0AF38 */
    acc = static_cast<i32>(edx);
    rowDst = edi;
    eax = static_cast<u32>(cols) - ebx;
    eax = eax * static_cast<u32>(step);
    edx = ecx + 0x10000u;
    edx += eax;
    edx >>= 16;
    ecx = (ecx & 0xFFFF0000u) | ((ecx + eax) & 0xFFFFu);
    rowPixels = edx;
    savedCols = static_cast<i32>(ebx);
    savedAcc = static_cast<i32>(ecx);
    rowStream = esi;
    eax = 0;

af7c:
    /* 0x18C0AF7C: count = edx; clear the count pixels at edi */
    count = edx;
    if (count == 0)
        goto afbe;
    if (static_cast<i32>(count) < 8)
        goto afae;
    while (static_cast<i32>(count) >= 8) {
        Wr32(edi, 0);
        Wr32(edi + 4, 0);
        Wr32(edi + 8, 0);
        Wr32(edi + 12, 0);
        count -= 8;
        edi += 0x10;
    }

afae:
    if (count == 0)
        goto afbe;
    do {
        Wr16(edi, 0);
        edi += 2;
        count -= 1;
    } while (static_cast<i32>(count) > 0);

afbe:
    /* 0x18C0AFBE falls into 0x18C0AFC4 */

afc4:
    /* 0x18C0AFC4: dec ebx; a negative result ends the row (every path that ends a stream column comes here) */
    ebx -= 1;
    if (static_cast<i32>(ebx) < 0)
        goto ae74;

    /* 0x18C0AFCB: the next stream byte: 0 skips, 1 is a skip run with the step, above 1 a colour column */
    eax = (eax & 0xFFFFFF00u) | Rd8(esi);
    esi += 1;
    if (static_cast<u8>(eax) < 1)
        goto b041;
    if (static_cast<u8>(eax) == 1)
        goto b09e;
    sum = static_cast<i64>(static_cast<i32>(ecx)) + static_cast<i64>(step);
    ecx += static_cast<u32>(step);
    if (sum < 0)
        goto afc4;
    pixel = Rd16(rowPtr + eax * 2);
    do {
        Wr16(edi, static_cast<u16>(pixel));
        edi += 2;
        sum = static_cast<i64>(static_cast<i32>(ecx)) - 0x10000;
        ecx -= 0x10000u;
    } while (sum >= 0);
    goto afc4;

ae40:
    /* 0x18C0AE40 */
    acc = static_cast<i32>(edx);
    if (static_cast<i32>(ebx) > 0)
        goto ae62;
    ebx += static_cast<u32>(cols);

ae62:
    /* 0x18C0AE62: read a byte; above 1 it is one column */
    eax = (eax & 0xFFFFFF00u) | Rd8(esi);
    esi += 1;
    if (static_cast<u8>(eax) <= 1)
        goto ae53;
    ebx -= 1;
    if (static_cast<i32>(ebx) > 0)
        goto ae62;

ae6c:
    rowStream = esi;
    goto aee6;

ae53:
    /* 0x18C0AE53: the count of a control byte; 0 ends the stream */
    eax = (eax & 0xFFFFFF00u) | Rd8(esi);
    esi += 1;
    if (static_cast<u8>(eax) == 0)
        goto b106;
    sum = static_cast<i64>(static_cast<i32>(ebx)) - static_cast<i64>(static_cast<i32>(eax));
    ebx -= eax;
    if (sum <= 0)
        goto ae6c;
    goto ae62;

b041:
    /* 0x18C0B041: a skip byte of count columns of zero pixels (the step) */
    ebx += 1;
    eax = (eax & 0xFFFFFF00u) | Rd8(esi);
    esi += 1;
    sum = static_cast<i64>(static_cast<i32>(ebx)) - static_cast<i64>(static_cast<i32>(eax));
    ebx -= eax;
    if (sum < 0)
        goto ae78;

b04d:
    sum = static_cast<i64>(static_cast<i32>(ecx)) + static_cast<i64>(step);
    ecx += static_cast<u32>(step);
    if (sum < 0)
        goto b095;
    do {
        Wr16(edi, 0);
        edi += 2;
        sum = static_cast<i64>(static_cast<i32>(ecx)) - 0x10000;
        ecx -= 0x10000u;
    } while (sum >= 0);

b095:
    eax -= 1;
    if (eax == 0)
        goto afc4;
    goto b04d;

b09e:
    /* 0x18C0B09E: a colour run of count pixels with the step, filled with 0x7000 */
    ebx += 1;
    eax = (eax & 0xFFFFFF00u) | Rd8(esi);
    esi += 1;
    if (static_cast<u8>(eax) == 0)
        goto b106;
    edx = ecx;
    ebx -= eax;
    edx += 0x10000u;
    eax = eax * static_cast<u32>(step);
    edx += eax;
    ecx = (ecx & 0xFFFF0000u) | ((ecx + eax) & 0xFFFFu);
    edx >>= 16;
    spanEnd = edi + edx * 2;
    while (static_cast<i32>(edx) >= 8) {
        Wr32(edi, 0x70007000u);
        Wr32(edi + 4, 0x70007000u);
        Wr32(edi + 8, 0x70007000u);
        Wr32(edi + 12, 0x70007000u);
        edx -= 8;
        edi += 0x10;
    }
    for (;;) {
        edx -= 1;
        if (static_cast<i32>(edx) < 0)
            break;
        Wr16(edi, 0x7000);
        edi += 2;
    }
    edi = spanEnd;
    eax = 0;
    goto afc4;

b106:
    /* 0x18C0B106: the stream ended: clear the rest of the row */
    edx = rowDst - edi;
    count = static_cast<u32>(pictureWidth) << 1;
    sum = static_cast<i64>(static_cast<i32>(edx)) + static_cast<i64>(static_cast<i32>(count));
    edx += count;
    if (sum <= 0)
        return;
    edx >>= 1;
    if (static_cast<i32>(edx) < 8)
        goto b14b;
    while (static_cast<i32>(edx) >= 8) {
        Wr32(edi, 0);
        Wr32(edi + 4, 0);
        Wr32(edi + 8, 0);
        Wr32(edi + 12, 0);
        edx -= 8;
        edi += 0x10;
    }
    if (edx == 0)
        return;

b14b:
    do {
        Wr16(edi, 0);
        edi += 2;
        edx -= 1;
    } while (static_cast<i32>(edx) > 0);
}

/* the raw pass (listing 0x18C0B197..0x18C0B562, pushal..popal): the same states as ObjectDrawHardwareBlit's blitter
 * with the zero and 0x7000 fills. A control byte 0 with a count of 0 writes nothing (the listing would run on through
 * memory there). */
void RawPass(u32 dstStart, const u16 *sourceRow, const u8 *stream, i32 pitch, i32 cols)
{
    u32 eax = 0, ebx = 0, ecx = 0, edx = 0, edi = 0, esi = 0;
    u32 rowPtr = 0;
    u16 bx = 0;

    rowPtr = static_cast<u32>(reinterpret_cast<uintptr_t>(sourceRow));
    esi = static_cast<u32>(reinterpret_cast<uintptr_t>(stream));
    edi = dstStart;
    edx = 0xFFFFFFFFu;
    ecx = static_cast<u32>(cols);
    eax = 0;

b1ca:
    /* 0x18C0B1CA: the next stream byte */
    eax = (eax & 0xFFFFFF00u) | Rd8(esi);
    esi += 1;
    if (static_cast<u8>(eax) > 1)
        goto b1b9;
    if (static_cast<u8>(eax) == 1)
        goto b47f;

    /* 0x18C0B1D7: a run of zero pixels of count columns */
    ebx = Rd8(esi);
    esi += 1;
    if (ebx <= ecx)
        goto b2da;
    edx += 1;
    ebx -= ecx;
    if (static_cast<i32>(ecx) < 0x10)
        goto b2bf;
    while (static_cast<i32>(ecx) >= 0x10) {
        for (u32 k = 0; k < 16; ++k)
            Wr16(edi + (edx + k) * 2, 0);
        edx += 0x10;
        ecx -= 0x10;
    }
    if (ecx != 0)
        goto b2bf;
    ecx = static_cast<u32>(cols);
    edx = 0xFFFFFFFFu;
    edi += static_cast<u32>(pitch);
    goto b2da;

b2bf:
    /* 0x18C0B2BF: the rest of the row is zero, then the next row starts */
    do {
        Wr16(edi + edx * 2, 0);
        edx += 1;
        ecx -= 1;
    } while (ecx != 0);
    ecx = static_cast<u32>(cols);
    edx = 0xFFFFFFFFu;
    edi += static_cast<u32>(pitch);

b2da:
    /* 0x18C0B2DA: the zero run continues: ebx columns of zero pixels */
    edx += 1;
    ecx -= ebx;
    if (ebx < 0x10)
        goto b38d;
    while (ebx >= 0x10) {
        for (u32 k = 0; k < 16; ++k)
            Wr16(edi + (edx + k) * 2, 0);
        edx += 0x10;
        ebx -= 0x10;
    }
    if (ebx == 0)
        goto b397;

b38d:
    while (ebx != 0) {
        Wr16(edi + edx * 2, 0);
        edx += 1;
        ebx -= 1;
    }

b397:
    edx -= 1;
    if (static_cast<i32>(ecx) > 0)
        goto b1ca;

b3a0:
    /* 0x18C0B3A0: the row is done */
    edi += static_cast<u32>(pitch);
    ecx = static_cast<u32>(cols);
    edx = 0xFFFFFFFFu;
    goto b1ca;

b1b9:
    /* 0x18C0B1B9: one colour column */
    edx += 1;
    bx = Rd16(rowPtr + eax * 2);
    ecx -= 1;
    Wr16(edi + edx * 2, bx);
    if (ecx == 0)
        goto b3a0;
    goto b1ca;

b47f:
    /* 0x18C0B47F: a run of 0x7000 of count columns; a count of 0 is the end of the stream */
    ebx = Rd8(esi);
    if (ebx == 0)
        goto b3b6;
    esi += 1;
    edx += 1;
    ecx -= ebx;
    if (ebx < 0x10)
        goto b549;
    while (ebx >= 0x10) {
        for (u32 k = 0; k < 16; ++k)
            Wr16(edi + (edx + k) * 2, 0x7000);
        edx += 0x10;
        ebx -= 0x10;
    }
    if (ebx == 0)
        goto b397;

b549:
    while (ebx != 0) {
        Wr16(edi + edx * 2, 0x7000);
        edx += 1;
        ebx -= 1;
    }
    goto b397;

b3b6:
    /* 0x18C0B3B6: the end of the stream: the rest of the row is zero */
    if (ecx == 0)
        return;
    edx += 1;
    if (ecx < 0x10)
        goto b558;
    while (ecx >= 0x10) {
        for (u32 k = 0; k < 16; ++k)
            Wr16(edi + (edx + k) * 2, 0);
        edx += 0x10;
        ecx -= 0x10;
    }
    if (ecx == 0)
        return;

b558:
    do {
        Wr16(edi + edx * 2, 0);
        edx += 1;
        ecx -= 1;
    } while (ecx != 0);
}

} /* namespace */

/* not in the original: the picture from the sprite atlas, decoded and uploaded only when it is new. False: not handled,
 * the original's cache takes it */
bool RunFromAtlas(u16 *rowBuf, const u8 *stream, i32 cols, i32 rows, float x, float y, u32 recordKey, u8 entryFlag,
                  u8 drawFlags, u8 recordFlag)
{
    /* the decoded picture with a row of margin above and below, at most kMaxPictureSize each way */
    constexpr i32 kRow = GfxSpriteAtlas::kMaxPictureSize;
    static u16 decoded[(kRow + 4) * kRow];

    const bool scaled = !(ObjectDrawGlobals::OffsetScale() >= GfxRecordTable::PictureSizeLimit());
    const bool picture = scaled && (drawFlags & 0x40u) != 0;
    i32 width = cols;
    i32 height = rows;
    if (picture) {
        width = static_cast<i32>(ScaledRounded(cols, ObjectDrawGlobals::OffsetScale()) + 1u);
        height = static_cast<i32>(ScaledRounded(rows, ObjectDrawGlobals::OffsetScale()) + 1u);
    }
    if (width <= 0 || height <= 0 || width >= kRow || height >= kRow)
        return false;
    opengl::GlContext &context = opengl::GlContext::Instance();
    if (!context.Use(opengl::SoftDisplay::Instance().Window()))
        return false;

    GfxSpriteAtlas &atlas = GfxSpriteAtlas::Instance();
    const GfxSpriteAtlas::Key key = {stream,
                                     atlas.HashColours(rowBuf, stream),
                                     picture ? FloatBits(ObjectDrawGlobals::OffsetScale()) : 0u,
                                     static_cast<u16>(width),
                                     static_cast<u16>(height),
                                     static_cast<u16>(cols),
                                     static_cast<u16>(rows)};
    i32 entry = atlas.Find(key);
    if (entry < 0) {
        memset(decoded, 0, static_cast<size_t>(height + 4) * kRow * 2);
        u16 *const first = decoded + 2 * kRow;
        const u32 dst = static_cast<u32>(reinterpret_cast<uintptr_t>(first));
        if (picture)
            ScaledPass(dst, rowBuf, stream, kRow * 2, cols, ObjectDrawGlobals::Sizes()[cols],
                       ObjectDrawGlobals::Sizes()[rows], *ObjectDrawGlobals::Step());
        else
            RawPass(dst, rowBuf, stream, kRow * 2, cols);

        /* the cache texture of the original has the format the colours are made for */
        const opengl::SurfacePixels format = static_cast<opengl::SoftSurface *>(
            static_cast<IDirectDrawSurface7 *>(CurrentCache()->surface4))->Format();
        entry = atlas.Add(key, first, kRow, format);
        if (entry < 0) { /* full: draw what refers to it, then start over */
            engine::gfxengine::S4R_GfxRecordTable_Flush();
            atlas.Clear();
            entry = atlas.Add(key, first, kRow, format);
        }
    }
    GfxRecordTable::AppendAtlas(recordKey, FloatBits(x), FloatBits(y), entry,
                                static_cast<u8>(entryFlag | drawFlags | 0x10u), recordFlag);
    return true;
}

void ObjectDrawCacheEntry::Run(uint32_t key, uint16_t *rowBuf, const uint8_t *stream, int32_t cols, int32_t rows,
                               float x, float y, uint32_t recordKey, uint8_t entryFlag, uint8_t drawFlags,
                               uint8_t recordFlag)
{
    if (GfxSpriteAtlas::Enabled() &&
        RunFromAtlas(rowBuf, stream, cols, rows, x, y, recordKey, entryFlag, drawFlags, recordFlag))
        return;

    GfxCacheManager *cache = CurrentCache();

    /* 0x18C0AC51..0x18C0AC60: a key in the cache only appends the record (0x18C0B595) */
    const int32_t found = static_cast<int32_t>(cache->FindKey(key));
    if (found >= 0) {
        AppendRecord(recordKey, x, y, found, entryFlag, drawFlags, recordFlag);
        return;
    }

    /* 0x18C0AC6B: scaled = OffsetScale < PictureSizeLimit (the C0 of the compare; unordered counts as less) */
    const bool scaled = !(ObjectDrawGlobals::OffsetScale() >= GfxRecordTable::PictureSizeLimit());
    const bool picture = scaled && (drawFlags & 0x40u) != 0;
    int32_t width = cols;
    int32_t height = rows;
    if (picture) {
        width = static_cast<int32_t>(ScaledRounded(cols, ObjectDrawGlobals::OffsetScale()) + 1u);
        height = static_cast<int32_t>(ScaledRounded(rows, ObjectDrawGlobals::OffsetScale()) + 1u);
    }

    /* 0x18C0ACAA..0x18C0ACD5: AddEntry; on failure Flush and AddEntry once more (0x18C0ACD9..0x18C0AD06) */
    uint32_t outX = 0;
    uint32_t outY = 0;
    if (static_cast<uint8_t>(engine::gfxengine::S4R_GfxCacheManager_AddEntry(cache, x, y, width, height, recordKey, entryFlag, &outX, &outY)) == 0) {
        engine::gfxengine::S4R_GfxRecordTable_Flush();
        engine::gfxengine::S4R_GfxCacheManager_AddEntry(cache, x, y, width, height, recordKey, entryFlag, &outX, &outY);
    }

    /* 0x18C0AD06..0x18C0AD49: LockSurface0(&pitch, &surface); the first pixel of the entry */
    uint32_t pitch = 0;
    uint32_t surface = 0;
    engine::gfxengine::S4R_GfxCacheManager_LockSurface0(cache, &pitch, &surface);
    const int32_t product = static_cast<int32_t>(pitch * outY);
    const int32_t sign = product < 0 ? -1 : 0;                 /* cdq */
    const int32_t half = (product - sign) >> 1;                 /* sub eax,edx; sar eax,1 */
    const uint32_t dst = surface + 2u * (static_cast<uint32_t>(half) + outX);

    if (picture) {
        /* 0x18C0AD5C..0x18C0ADB5 */
        ScaledPass(dst, rowBuf, stream, pitch, cols, ObjectDrawGlobals::Sizes()[cols], ObjectDrawGlobals::Sizes()[rows],
                   *ObjectDrawGlobals::Step());
    } else {
        /* 0x18C0B15C..0x18C0B1A4 */
        RawPass(dst, rowBuf, stream, static_cast<int32_t>(pitch), cols);
    }

    /* 0x18C0B563..0x18C0B5B4: UnlockSurface0; the key goes to the key table after the last entry; Append it */
    engine::gfxengine::S4R_GfxCacheManager_UnlockSurface0(cache);
    cache = CurrentCache();
    const uint32_t keyCount = cache->keyCount;
    static_cast<GfxPictureManager *>(cache)->pictureKeys[keyCount - 1u] = key; /* mov [cache+keyCount*4+0x820] */
    AppendRecord(recordKey, x, y, static_cast<int32_t>(keyCount) - 1, entryFlag, drawFlags, recordFlag);
}

} /* namespace engine::gfxengine::objectdraw */
