/*
 * ObjectDrawHardwareCachedPicture.cpp - the helper 0x18C0BCB0 of the hardware object draws (see the header).
 *
 * Branches, in the order of the listing (the call sites are the seven hardware draws):
 *  1. width or height above 0x200 (signed): trace level 0 of the two strings at 0x18C38F38 and 0x18C38F0C; return 0.
 *  2. the kind is not 0x10, 0x20 or 0x40: draw 0x18C0AC40 with flag 0x40 when OffsetScale < PictureSizeLimit (or the
 *     compare is unordered), else 0 (the 9th and 10th arguments are 0 and flag); return 1.
 *  3. the table pair of the index (GfxTable40ED8, 0x18C40ED8) has a non-zero first byte: Append the record; return 1.
 *  4. otherwise, when the device's unknown714 is above 0: AddEntry on the cache managers 1 .. cacheCount-1 (a null
 *     manager ends the search) until one returns a low byte != 0. When none does, unknown714 is decremented.
 *  5. no entry: draw 0x18C0AC40 with the flag as the 9th argument and 0 as the 10th; return 1.
 *  6. an entry i: LockSurface4 of manager i, the globals, the decode into the locked texture, UnlockSurface4, SetPair
 *     (index, i, keyCount - 1) and the Append with the pair re-read; return 1.
 *
 * Names are GUESSES from what the helper does. The x87 compare of branch 2 is done with float compares: the listing
 * loads OffsetScale and compares it with PictureSizeLimit with fcomp, and reads only C0 (the 'below' bit, set when
 * unordered too), so flag = !(scale >= limit) ? 0x40 : 0 gives the same result for NaN.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/objectdraw/CacheCalls.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/GfxTable40ED8.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPictureGlobals.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* the 11-argument cdecl draw 0x18C0AC40 (not rebuilt yet; called by its address, the caller cleans) */
typedef void(CC_CDECL *DrawFn11)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                 uint32_t, uint32_t, uint32_t);

/* 0x18C0AC40 with the arguments in the order of the listing's pushes: the first argument is the index */
void CallDraw18C0AC40(uint32_t index, uint32_t a1, uint32_t a2, uint32_t width, uint32_t height, uint32_t a7,
                      uint32_t a8, uint32_t key, uint32_t ninth, uint32_t tenth, uint32_t eleventh)
{
    reinterpret_cast<DrawFn11>(static_cast<uintptr_t>(0x18C0AC40u))(index, a1, a2, width, height, a7, a8, key, ninth,
                                                                     tenth, eleventh);
}

/* the trace of the size check: IAT slot 0x18C31000 (BBSupportTracePrintF), level 0 */
GfxTraceFn TraceFn()
{
    return reinterpret_cast<GfxTraceFn>(IAT_PTR(0x18C31000));
}

const char *StringAt(uint32_t address)
{
    return reinterpret_cast<const char *>(static_cast<uintptr_t>(address));
}

uint16_t *PixelAt(uint32_t address)
{
    return reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(address));
}

/* writes `count` pixels of `value` from column `first` of the row that starts at `rowDst` (listing: mov word [edi+edx*2]) */
void FillRun(uint32_t rowDst, int32_t first, int32_t count, uint16_t value)
{
    for (int32_t k = 0; k < count; ++k)
        *PixelAt(rowDst + (uint32_t)(first + k) * 2u) = value;
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawHardwareCachedPicture::Run(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                                                      uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10,
                                                      uint32_t a11, uint32_t a12)
{
    const int32_t width = (int32_t)a5;
    const int32_t height = (int32_t)a6;

    /* 1. size limit (signed compares, as the listing's jg) */
    if (width > 0x200 || height > 0x200) {
        TraceFn()(0u, StringAt(0x18C38F38u), a4, a3, a5, a6);
        TraceFn()(0u, StringAt(0x18C38F0Cu));
        return 0;
    }

    /* 2. kinds other than 0x10, 0x20 and 0x40 go to the draw 0x18C0AC40 with the flag */
    if (a4 != 0x10u && a4 != 0x20u && a4 != 0x40u) {
        const float scale = ObjectDrawGlobals::OffsetScale();
        const float limit = GfxRecordTable::PictureSizeLimit();
        const uint32_t flag = (scale >= limit) ? 0u : 0x40u;
        CallDraw18C0AC40(a3, a1, a2, a5, a6, a7, a8, a10, 0u, flag, a9);
        return 1;
    }

    /* 3. a table pair with a non-zero first byte: the record goes to the record table */
    GfxTable40ED8 *table = GfxTable40ED8::Instance();
    if (table->pairs[a3][0] != 0) {
        CacheCalls::Append(a10, a7, a8, table->pairs[a3][0], table->pairs[a3][1], a11, a12, a9);
        return 1;
    }

    /* 4. a cache entry: the device's unknown714 budget and the cache managers 1 .. cacheCount-1 */
    GfxDeviceFields *device = GfxDeviceFields::Of(GfxDevice::Current());
    bool placed = false;
    int32_t entry = 1;
    uint32_t outX = 0;
    uint32_t outY = 0;
    if ((int32_t)device->unknown714 > 0) {
        for (entry = 1; (int32_t)device->cacheCount > entry; ++entry) {
            GfxCacheManager *manager = static_cast<GfxCacheManager *>(device->cacheManagers[entry]);
            if (manager == nullptr)
                break;
            /* the listing pushes the two out pointers first, so outX is [ebp-4] and outY is [ebp-8] */
            if ((uint8_t)CacheCalls::AddEntry(manager, 0.0f, 0.0f, width, height, a10, (uint8_t)a11, &outX, &outY)) {
                placed = true;
                break;
            }
        }
        if (!placed) {
            /* the listing decrements unknown714 on every path that found no entry */
            device->unknown714 -= 1;
        }
    }

    /* 5. no entry: the draw 0x18C0AC40 with 0 and the flag as the 9th and 10th arguments */
    if (!placed) {
        CallDraw18C0AC40(a3, a1, a2, a5, a6, a7, a8, a10, a11, 0u, a9);
        return 1;
    }

    /* 6. entry i is placed: lock it, decode the picture into the locked texture, unlock it */
    GfxCacheManager *manager = static_cast<GfxCacheManager *>(device->cacheManagers[entry]);
    /* the out slots of LockSurface4 are the arguments: the pitch slot starts with the height, the surface slot with kind */
    uint32_t pitch = a6;
    uint32_t surface = a4;
    CacheCalls::LockSurface4(manager, &pitch, &surface);

    const int32_t pitchBytes = (int32_t)pitch;
    ObjectDrawHardwareCachedPictureGlobals::Pitch() = pitchBytes;
    ObjectDrawHardwareCachedPictureGlobals::Width() = width;
    ObjectDrawHardwareCachedPictureGlobals::Height() = height;
    /* dst = surface + 2 * ((pitch * y) / 2 + x), with the signed division of the listing (cdq, sub, sar) */
    const int32_t halfRow = (int32_t)((uint32_t)pitchBytes * outY) / 2;
    const uint32_t dst = surface + (uint32_t)(halfRow + (int32_t)outX) * 2u;
    ObjectDrawHardwareCachedPictureGlobals::Dst() = dst;
    ObjectDrawHardwareCachedPictureGlobals::SourceRow() = a1;
    ObjectDrawHardwareCachedPictureGlobals::Stream() = a2;
    const int32_t step = *ObjectDrawGlobals::Step();
    ObjectDrawHardwareCachedPictureGlobals::StepValue() = step;

    DecodeRows(reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(a1)),
               reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(a2)), dst, width, pitchBytes);

    /* the unlock, then SetPair (index, entry, the key count of the manager - 1) */
    CacheCalls::UnlockSurface4(manager);
    const uint32_t lastKey = manager->keyCount - 1u;
    CacheCalls::SetPair(table, a3, (uint8_t)entry, (uint8_t)lastKey);

    /* the record again with the pair as SetPair left it */
    CacheCalls::Append(a10, a7, a8, table->pairs[a3][0], table->pairs[a3][1], a11, a12, a9);
    return 1;
}

void ObjectDrawHardwareCachedPicture::DecodeRows(const uint16_t *row, const uint8_t *in, uint32_t dst, int32_t w,
                                                 int32_t pitch)
{
    /* the registers of the listing: edi = row start (dst), edx = col (the last written column, -1 at a row start),
     * ecx = left (the columns of the row still to write) */
    uint32_t rowDst = dst;
    int32_t col = -1;
    int32_t left = w;

    for (;;) {
        const uint8_t ctl = *in++;

        if (ctl > 1) {
            /* a colour column: one pixel of the scaled row; the row ends when left reaches 0 */
            ++col;
            *PixelAt(rowDst + (uint32_t)col * 2u) = row[ctl];
            if (--left == 0) {
                rowDst += (uint32_t)pitch;
                left = w;
                col = -1;
            }
            continue;
        }

        if (ctl == 0) {
            /* a skip of n columns (zero pixels); n above left wraps once into the next row */
            const uint8_t n = *in++;
            if ((uint32_t)n <= (uint32_t)left) {
                FillRun(rowDst, col + 1, n, 0);
                col += n;
                left -= n;
            } else {
                const int32_t rest = (int32_t)n - left;
                FillRun(rowDst, col + 1, left, 0);
                rowDst += (uint32_t)pitch;
                left = w;
                col = -1;
                FillRun(rowDst, col + 1, rest, 0);
                col += rest;
                left -= rest;
            }
        } else {
            /* ctl == 1: a run of n shadow pixels 0x7000; a count of 0 ends the stream */
            const uint8_t n = *in;
            if (n == 0) {
                if (left != 0)
                    FillRun(rowDst, col + 1, left, 0);
                return;
            }
            ++in;
            FillRun(rowDst, col + 1, n, 0x7000);
            col += n;
            left -= n;
        }

        /* after a run: the row ends when left is not above 0 */
        if (left <= 0) {
            rowDst += (uint32_t)pitch;
            left = w;
            col = -1;
        }
    }
}

} /* namespace engine::gfxengine::objectdraw */
