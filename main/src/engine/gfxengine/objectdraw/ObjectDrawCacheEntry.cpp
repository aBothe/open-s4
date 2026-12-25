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
 * exact value); cmp uses the exact difference. The x87 sequences are the listing's fild, fmul, fistp (round to nearest).
 */
#include <stdint.h>
#include <string.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/CacheCalls.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntryGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i32 = int32_t;
using i64 = int64_t;
using Globals = ObjectDrawCacheEntryGlobals;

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

/* fild dword v; fmul dword factor; fistp qword: the low dword of the rounded product */
u32 ScaledRounded(i32 value, float factor)
{
    int64_t result;
    __asm__ volatile("fildl %[v]\n\t"
                     "fmuls %[f]\n\t"
                     "fistpll %[r]"
                     : [r] "=m"(result)
                     : [v] "m"(value), [f] "m"(factor)
                     : "st");
    return static_cast<u32>(result);
}

/* the cache manager of the current device: the pointer at +0x6FC (pictureManagers[0]) */
GfxCacheManager *CurrentCache()
{
    return *reinterpret_cast<GfxCacheManager **>(reinterpret_cast<uint8_t *>(GfxDevice::Current()) + 0x6FC);
}

/* 0x18C0AC40 + the Append: the record of the entry (argument 3 is 0, argument 5 is the index) */
void AppendRecord(u32 recordKey, float x, float y, i32 index, u8 entryFlag, u8 drawFlags, u8 recordFlag)
{
    CacheCalls::Append(recordKey, FloatBits(x), FloatBits(y), 0, static_cast<u8>(index), entryFlag,
                           static_cast<u8>(drawFlags | 0x10u), recordFlag);
}

/* the scaled pass (listing 0x18C0ADBA..0x18C0B156, pushal..popal). The registers of the listing are locals here; the
 * globals the pass stores are in ObjectDrawCacheEntryGlobals. */
void ScaledPass()
{
    u32 eax = 0, ebx = 0, ecx = 0, edx = 0, edi = 0, esi = 0, count = 0;
    u32 tmp = 0, dx = 0;
    i64 sum = 0;
    const u32 rowPtr = Globals::PictureRow();

    /* 0x18C0ADBA: the row must be below ClipBottom and its bottom must not be above 0 */
    ebx = static_cast<u32>(Globals::Row());
    if (static_cast<i32>(ebx) >= ObjectDrawGlobals::ClipBottom())
        return;
    sum = static_cast<i64>(static_cast<i32>(ebx)) + static_cast<i64>(Globals::PictureHeight());
    ebx = static_cast<u32>(sum);
    if (sum < 0)
        return;

    /* 0x18C0ADDF..0x18C0AE43 */
    edi = Globals::PictureDst();
    esi = Globals::PictureStream();
    edx = 0;
    eax = static_cast<u32>(Globals::Row()) - 1u;
    eax = eax * Globals::PicturePitch();
    edi += eax;
    edi += static_cast<u32>(Globals::ColumnOffset());
    edi += static_cast<u32>(Globals::ColumnOffset());
    Globals::Dst() = edi;
    Globals::Stream() = esi;
    Globals::RowPixels() = 0;
    eax = 0;
    ebx = static_cast<u32>(Globals::PictureCols());
    Globals::SavedCols() = static_cast<i32>(ebx);
    ecx = static_cast<u32>(ObjectDrawGlobals::FracStart());
    Globals::Acc() = static_cast<i32>(ecx);
    Globals::SavedAcc() = static_cast<i32>(ecx);
    /* jmp 0x18C0AE74 */
    goto ae74;

ae78:
    /* 0x18C0AE78: the row is cleared to its end */
    edx = Globals::Dst() - edi;
    count = static_cast<u32>(Globals::PictureWidth()) << 1;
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
    edi = Globals::Dst();
    edx = static_cast<u32>(Globals::Acc());
    ecx = static_cast<u32>(ObjectDrawGlobals::FracStart());   /* 0x18C0AEDA */

aee6:
    /* 0x18C0AEE6: acc += step; a negative sum starts the next source column */
    sum = static_cast<i64>(static_cast<i32>(edx)) + static_cast<i64>(Globals::StepCopy());
    edx += static_cast<u32>(Globals::StepCopy());
    if (sum < 0)
        goto ae40;

    /* 0x18C0AEF2: the row ends: the next row, the acc drops by one pixel */
    edi += Globals::PicturePitch();
    Globals::Row() += 1;
    ebx += static_cast<u32>(Globals::PictureCols());
    sum = static_cast<i64>(static_cast<i32>(edx)) - 0x10000;
    edx -= 0x10000u;
    if (sum < 0)
        goto af38;
    edx -= static_cast<u32>(Globals::StepCopy());
    esi = Globals::Stream();
    Globals::Acc() = static_cast<i32>(edx);
    edx = Globals::RowPixels();
    Globals::Dst() = edi;
    ebx = static_cast<u32>(Globals::SavedCols());
    ecx = static_cast<u32>(Globals::SavedAcc());
    goto af7c;

af38:
    /* 0x18C0AF38 */
    Globals::Acc() = static_cast<i32>(edx);
    Globals::Dst() = edi;
    eax = static_cast<u32>(Globals::PictureCols()) - ebx;
    eax = eax * static_cast<u32>(Globals::StepCopy());
    edx = ecx + 0x10000u;
    edx += eax;
    edx >>= 16;
    ecx = (ecx & 0xFFFF0000u) | ((ecx + eax) & 0xFFFFu);
    Globals::RowPixels() = edx;
    Globals::SavedCols() = static_cast<i32>(ebx);
    Globals::SavedAcc() = static_cast<i32>(ecx);
    Globals::Stream() = esi;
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
    sum = static_cast<i64>(static_cast<i32>(ecx)) + static_cast<i64>(Globals::StepCopy());
    ecx += static_cast<u32>(Globals::StepCopy());
    if (sum < 0)
        goto afc4;
    dx = Rd16(rowPtr + eax * 2);
    do {
        Wr16(edi, static_cast<u16>(dx));
        edi += 2;
        sum = static_cast<i64>(static_cast<i32>(ecx)) - 0x10000;
        ecx -= 0x10000u;
    } while (sum >= 0);
    goto afc4;

ae40:
    /* 0x18C0AE40 */
    Globals::Acc() = static_cast<i32>(edx);
    if (static_cast<i32>(ebx) > 0)
        goto ae62;
    ebx += static_cast<u32>(Globals::PictureCols());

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
    Globals::Stream() = esi;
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
    sum = static_cast<i64>(static_cast<i32>(ecx)) + static_cast<i64>(Globals::StepCopy());
    ecx += static_cast<u32>(Globals::StepCopy());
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
    eax = eax * static_cast<u32>(Globals::StepCopy());
    edx += eax;
    ecx = (ecx & 0xFFFF0000u) | ((ecx + eax) & 0xFFFFu);
    edx >>= 16;
    tmp = edi + edx * 2;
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
    edi = tmp;
    eax = 0;
    goto afc4;

b106:
    /* 0x18C0B106: the stream ended: clear the rest of the row */
    edx = Globals::Dst() - edi;
    count = static_cast<u32>(Globals::PictureWidth()) << 1;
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
void RawPass()
{
    u32 eax = 0, ebx = 0, ecx = 0, edx = 0, edi = 0, esi = 0;
    u32 rowPtr = 0;
    u16 bx = 0;

    rowPtr = Globals::RawRow();
    esi = Globals::RawStream();
    edi = Globals::RawDst();
    edx = 0xFFFFFFFFu;
    ecx = static_cast<u32>(Globals::RawCols());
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
    ecx = static_cast<u32>(Globals::RawCols());
    edx = 0xFFFFFFFFu;
    edi += static_cast<u32>(Globals::RawPitch());
    goto b2da;

b2bf:
    /* 0x18C0B2BF: the rest of the row is zero, then the next row starts */
    do {
        Wr16(edi + edx * 2, 0);
        edx += 1;
        ecx -= 1;
    } while (ecx != 0);
    ecx = static_cast<u32>(Globals::RawCols());
    edx = 0xFFFFFFFFu;
    edi += static_cast<u32>(Globals::RawPitch());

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
    edi += static_cast<u32>(Globals::RawPitch());
    ecx = static_cast<u32>(Globals::RawCols());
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

void ObjectDrawCacheEntry::Run(uint32_t key, uint16_t *rowBuf, const uint8_t *stream, int32_t cols, int32_t rows,
                               float x, float y, uint32_t recordKey, uint8_t entryFlag, uint8_t drawFlags,
                               uint8_t recordFlag)
{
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
    if (static_cast<uint8_t>(CacheCalls::AddEntry(cache, x, y, width, height, recordKey, entryFlag, &outX, &outY)) == 0) {
        CacheCalls::Flush();
        CacheCalls::AddEntry(cache, x, y, width, height, recordKey, entryFlag, &outX, &outY);
    }

    /* 0x18C0AD06..0x18C0AD49: LockSurface0(&pitch, &surface); the first pixel of the entry */
    uint32_t pitch = 0;
    uint32_t surface = 0;
    CacheCalls::LockSurface0(cache, &pitch, &surface);
    const int32_t product = static_cast<int32_t>(pitch * outY);
    const int32_t sign = product < 0 ? -1 : 0;                 /* cdq */
    const int32_t half = (product - sign) >> 1;                 /* sub eax,edx; sar eax,1 */
    const uint32_t dst = surface + 2u * (static_cast<uint32_t>(half) + outX);

    if (picture) {
        /* 0x18C0AD5C..0x18C0ADB5 */
        Globals::PictureDst() = dst;
        Globals::PictureRow() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rowBuf));
        Globals::PicturePitch() = pitch;
        Globals::PictureStream() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(stream));
        Globals::PictureCols() = cols;
        Globals::PictureRows() = rows;
        Globals::PictureWidth() = ObjectDrawGlobals::Sizes()[cols];
        Globals::PictureHeight() = ObjectDrawGlobals::Sizes()[rows];
        Globals::ColumnOffset() = 0;
        Globals::Row() = 0;
        Globals::StepCopy() = *ObjectDrawGlobals::Step();
        ScaledPass();
    } else {
        /* 0x18C0B15C..0x18C0B1A4 */
        Globals::RawDst() = dst;
        Globals::RawRow() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rowBuf));
        Globals::RawStream() = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(stream));
        Globals::RawPitch() = static_cast<int32_t>(pitch);
        Globals::RawCols() = cols;
        Globals::RawRows() = rows;
        Globals::RawStep() = *ObjectDrawGlobals::Step();
        RawPass();
    }

    /* 0x18C0B563..0x18C0B5B4: UnlockSurface0; the key goes to the key table after the last entry; Append it */
    CacheCalls::UnlockSurface0(cache);
    cache = CurrentCache();
    const uint32_t keyCount = cache->keyCount;
    Wr32(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cache)) + 0x820u + keyCount * 4u, key);
    AppendRecord(recordKey, x, y, static_cast<int32_t>(keyCount) - 1, entryFlag, drawFlags, recordFlag);
}

} /* namespace engine::gfxengine::objectdraw */
