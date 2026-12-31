/*
 * ObjectDrawHardwareSlot3.cpp - GfxEngine.dll 0x18C09230, the hardware object draw of table position 3 (cdecl, six
 * stack arguments, result in al). Listing: scratchpad lst\18c09230.asm (nops removed). Names are GUESSES.
 *
 * What the listing does, in order (the parts are the listing's own sections):
 *  0. info+4 (the source row) NULL: result 0. The base record is the larger (unsigned) of info+0 and info+0x58: its
 *     width or height >= 0x200: trace 0x18C38DC0, result 0. (A base of 0 would fault in the listing; here result 0.)
 *  1. Bounding box from the object's record lists, starting at minL = 0, minT = 0, maxR = baseW, maxB = baseH:
 *       - info+0x218 (10 entries, stride 16: stream, rowBuf, x, y) and info+0xC8 (21 entries: stream, rowBuf, x, y;
 *         the header is four unsigned bytes);
 *       - the pair info+0x50 (x = info+0x18, y = info+0x1C), when it is not NULL.
 *     Horizontal: left = x - offX + baseOffX; if left < minL, minL = left, else maxR = max(maxR, left + w).
 *     Vertical: top = y - offY + baseOffY; if top < 0, minT = top (assigned, the last one wins), else
 *     maxB = max(maxB, top + h).
 *  2. Strips: right = maxR - baseW and bottom = maxB - baseH when positive; left = -minL and top = -minT when negative
 *     (all four start at 0). The extents (minL + left, maxR + left, minT + top, maxB + top) must satisfy
 *     0 <= minL + left, 0 <= minT + top, maxB + top < 0x200 and maxR + left < 0x200, else traces 0x18C38E1C and
 *     0x18C38DF4 and result 0.
 *  3. Floats: X = (float)(x >> 16), Y = (float)(y >> 16); xAdj = X - (baseOffX + left) * OffsetScale,
 *     yAdj = Y - (baseOffY + top) * OffsetScale. The culls (Culled) with the sizes at index maxR - minL and
 *     maxB - minT return 1 at once: nothing else is drawn.
 *  4. Second record (info+0x58, when not NULL): header signed words; the position from the offsets (left/top), culls
 *     as step 3, else blit with flag 1. A failed cull skips only this draw.
 *  5. First record (info+0, when not NULL): the same position with its own offsets; blit with flag 1, record flag
 *     = info+0x5C >> 8, key shadeFactor * 0x10101. With info+0x5C == 0 the listing goes on with steps 6 to 10; otherwise it
 *     goes straight to step 11.
 *  6. The four pointers info+0x20 (stride 4): blit each (x = y = 0, flag 0, body = the first record's size).
 *  7. Queue entry 1 (info+0x30 nonzero and *queueCount < 0x1FF): queue[0..5] = {-1, round(X - offX1 * s), round(Y - offY1 * s),
 *     info+0x30, info+4, shadeFactor}, *queueCount += 1.
 *  8. The ten info+0x218 entries: blit each, x = float(x - offX + baseOffX), y = float(y - offY + baseOffY), flag 0.
 *  9. The 21 info+0xC8 entries (unsigned header): the scratch copies 0x18C74A40 (384 bytes of the entry's rowBuf
 *     pointer, info+0xCC), 0x18C74BC0 (the palette row of info+0x2CB) and 0x18C74C00 (the record row at
 *     info+0xCC + (palette + 8) * 64) are written for each entry. Entry 20 with *queueCount < 0x1FF is not drawn: it writes
 *     queue entry 2 (queue[6..11] = {-2, round(X - (offX - x) * s), round(Y - (offY - y) * s), info+0x208, info+0x20C,
 *     (info+0x2CB << 16) + shadeFactor}, *queueCount += 1). The other entries blit from 0x18C74A40 with flag 0.
 *  10. The five pointers info+0x34 (stride 4): blit each like step 6.
 *  11. Pair info+0x50 (with info+0x54 as the row): blit with flag 0. Pair info+0x48 (with info+0x4C as the row), only
 *     when the pair info+0x50 was drawn: x = info+0x18 - offX48 - offX50 + baseOffX, the y likewise.
 *  12. The six entries of info+0x68 (ptr, rowBuf, x, y): zeroes the ptr, then, when ptr and rowBuf are not NULL and
 *     the culls pass, ObjectDrawCacheEntry::Run(key = word +10, rowBuf, stream +12, w, h, X - (sx - x) * s,
 *     Y - (sy - y) * s, shadeFactor * 0x10101, 0, 0, 0). The culls use the sizes of the record.
 *  13. The second draw: info+0x16 (a byte, index into 0x18C7631C) and the row 0x18C76758; the culls as step 3 (no
 *     strips, unsigned header words); then ObjectDrawHardwareCachedPicture::Run. Result 1.
 *
 * The x87 sequences keep the listing's rounding: the positions are float stores (fstp dword), the products are
 * extended precision, the integer positions are fistp qword (the low dword is used). The culls compare the sum of a
 * size and a position with a threshold in extended precision, as the listing does.
 * The 0x18CB7Dxx spill globals of the listing are locals here.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include <string.h>
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawQueueEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareBlit.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"
#include "msvc6.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot3.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* 32-bit wrapping arithmetic as the listing does it */
int32_t Add32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

int32_t Sub32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
}

/* the memory at address + offset as the listing reads it */
uint32_t DwordAt(uint32_t address, uint32_t offset)
{
    uint32_t value;
    memcpy(&value, reinterpret_cast<const void *>(static_cast<uintptr_t>(address + offset)), sizeof value);
    return value;
}

uint16_t WordAt(uint32_t address, uint32_t offset)
{
    uint16_t value;
    memcpy(&value, reinterpret_cast<const void *>(static_cast<uintptr_t>(address + offset)), sizeof value);
    return value;
}

int32_t SWordAt(uint32_t address, uint32_t offset)
{
    return static_cast<int16_t>(WordAt(address, offset));
}

uint8_t ByteAt(uint32_t address, uint32_t offset)
{
    return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(address + offset));
}

uint32_t *DwordPtr(uint32_t address)
{
    return reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address));
}

uint32_t Bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

/* position - offset * scale in extended precision (fild, fmul, fsubr), stored as a float (fstp dword) */
float OffsetFloat(float position, int32_t offset, float scale)
{
    float result;
    __asm__ __volatile__("fildl %1\n\t"
                         "fmuls %2\n\t"
                         "fsubrs %3\n\t"
                         "fstps %0"
                         : "=m"(result)
                         : "m"(offset), "m"(scale), "m"(position)
                         : "st");
    return result;
}

/* the same product and difference, rounded to the nearest integer by fistp qword; the low dword is the result */
int32_t OffsetRound(float position, int32_t offset, float scale)
{
    int64_t rounded;
    __asm__ __volatile__("fildl %1\n\t"
                         "fmuls %2\n\t"
                         "fsubrs %3\n\t"
                         "fistpll %0"
                         : "=m"(rounded)
                         : "m"(offset), "m"(scale), "m"(position)
                         : "st");
    return static_cast<int32_t>(static_cast<uint32_t>(rounded));
}

/* (size + offset) < threshold in extended precision: the C0 bit of fcomp (the listing's test ah,1 / jne) */
bool SumBelow(int32_t size, float offset, float threshold)
{
    uint16_t status;
    __asm__ __volatile__("fildl %1\n\t"
                         "fadds %2\n\t"
                         "fcomps %3\n\t"
                         "fnstsw %%ax"
                         : "=a"(status)
                         : "m"(size), "m"(offset), "m"(threshold)
                         : "st");
    return (status & 0x100) != 0;
}

float ClipRightF()
{
    return static_cast<float>(ObjectDrawGlobals::ClipRight());
}

float ClipLeftF()
{
    return static_cast<float>(ObjectDrawGlobals::ClipLeft());
}

float ClipBottomF()
{
    return static_cast<float>(ObjectDrawGlobals::ClipBottom());
}

/* 0x18C336C8: the threshold of the row sums (a float) */
float RowThreshold()
{
    return constants::kZero;
}

/* the trace of the draw: IAT slot 0x18C31000 (BBSupportTracePrintF), level 0 */
void Trace(const char *message)
{
    engine::gfxengine::GfxImports::trace(0u, message);
}

/* the culls of the listing (the same order): the position past ClipRight or ClipBottom, or a size sum below the
 * left or the row threshold. true: the draw is culled (the listing jumps away). */
bool Culled(float fx, float fy, int32_t sizeX, int32_t sizeY)
{
    if (ClipRightF() < fx)
        return true;
    if (ClipBottomF() < fy)
        return true;
    if (SumBelow(ObjectDrawGlobals::Sizes()[sizeX], fx, ClipLeftF()))
        return true;
    if (SumBelow(ObjectDrawGlobals::Sizes()[sizeY], fy, RowThreshold()))
        return true;
    return false;
}

/* what every draw of this object shares: the position, the strips and the key */
struct Frame {
    uint32_t shadeFactor;        /* the shade factor of the object draw (Run's first argument) */
    uint32_t info;
    uint32_t queue;        /* the queue entries, six dwords each */
    uint32_t queueCount;   /* pointer to the queue counter */
    uint32_t row;          /* info+4: the 256-pixel source row */
    float X;               /* the x of the object, >> 16, as a float */
    float Y;               /* the y of the object, >> 16, as a float */
    float scale;           /* ObjectDrawGlobals::OffsetScale */
    int32_t baseOffX;      /* the base record's x offset */
    int32_t baseOffY;      /* the base record's y offset */
    int32_t left;
    int32_t right;
    int32_t top;
    int32_t bottom;
    uint32_t key;          /* shadeFactor * 0x10101 */
};

/* ObjectDrawHardwareBlit::Draw with the frame's strips and key. Addresses are passed as the listing has them. */
void Blit(const Frame &f, uint32_t unused, uint32_t rowAddress, uint32_t streamAddress, int32_t w, int32_t h, float x,
          float y, uint32_t recordFlag, uint8_t flag)
{
    engine::gfxengine::objectdraw::ObjectDrawHardwareBlit::Draw(unused, reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(rowAddress)),
                                 reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(streamAddress)), w, h, x, y,
                                 recordFlag, f.key, f.left, f.right, f.top, f.bottom, flag);
}

/* the +0x20 and +0x34 groups: pointers of the array, x = y = 0, flag 0 */
void DrawPlainGroup(const Frame &f, const uint32_t *streams, uint32_t count, int32_t w1, int32_t h1)
{
    for (uint32_t k = 0; k < count; ++k) {
        const uint32_t p = streams[k];
        if (p == 0)
            continue;
        Blit(f, WordAt(p, 8), f.row, p + 12, w1, h1, 0.0f, 0.0f, 0, 0);
    }
}

/* the second record (info+0x58): drawn when its culls pass, with flag 1 */
void DrawSecondRecord(const Frame &f, uint32_t rec2)
{
    const int32_t w = SWordAt(rec2, 0);
    const int32_t h = SWordAt(rec2, 2);
    const int32_t offX = SWordAt(rec2, 4);
    const int32_t offY = SWordAt(rec2, 6);
    const float x2 = OffsetFloat(f.X, Add32(offX, f.left), f.scale);
    const float y2 = OffsetFloat(f.Y, Add32(offY, f.top), f.scale);
    if (Culled(x2, y2, w, h))
        return;
    Blit(f, static_cast<uint32_t>(SWordAt(rec2, 10)), f.row, rec2 + 12, w, h, x2, y2, 0, 1);
}

/* queue entry 1 (listing 18C0969E..18C09868 region, the writes at 18C09868 end): queue[0..5] */
void QueueFirst(const Frame &f, int32_t offX1, int32_t offY1)
{
    if (drawobjects::ObjectRecord::FromWord(f.info)->queuedStream == 0 || static_cast<int32_t>(*DwordPtr(f.queueCount)) >= 0x1FF)
        return;
    ObjectDrawQueueEntry *const queued = reinterpret_cast<ObjectDrawQueueEntry *>(static_cast<uintptr_t>(f.queue));
    queued->kind = -1;
    queued->x = OffsetRound(f.X, offX1, f.scale);
    queued->y = OffsetRound(f.Y, offY1, f.scale);
    queued->stream = drawobjects::ObjectRecord::FromWord(f.info)->queuedStream;
    queued->row = f.row;
    queued->shade = f.shadeFactor;
    ++*DwordPtr(f.queueCount);
}

/* info+0x218 entries (stride 16: stream, rowBuf, x, y): drawn with flag 0 at the integer positions */
void DrawRecordEntries(const Frame &f)
{
    for (uint32_t i = 0; i < 10; ++i) {
        drawobjects::ObjectRecordEntry &e = drawobjects::ObjectRecord::FromWord(f.info)->entries[i];
        const uint32_t p = e.stream;
        if (p == 0)
            continue;
        const uint32_t rowBuf = e.row;
        const int32_t w = SWordAt(p, 0);
        const int32_t h = SWordAt(p, 2);
        const int32_t offX = SWordAt(p, 4);
        const int32_t offY = SWordAt(p, 6);
        const int32_t lx = Add32(Sub32(e.x, offX), f.baseOffX);
        const int32_t ty = Add32(Sub32(e.y, offY), f.baseOffY);
        Blit(f, static_cast<uint32_t>(SWordAt(p, 10)), rowBuf, p + 12, w, h, static_cast<float>(lx),
             static_cast<float>(ty), 0, 0);
    }
}

/* info+0xC8 entries (stride 16: unsigned header w, h, offX, offY; stream +8; x, y, rowBuf at +0xCC), listing
 * 18C09933..18C09B00 with the queue entry 2 on the last one */
void DrawScratchEntries(const Frame &f)
{
    for (uint32_t i = 0; i < 21; ++i) {
        drawobjects::ObjectRecordEntry &e = drawobjects::ObjectRecord::FromWord(f.info)->shortEntries[i];
        const uint32_t p = e.stream;
        if (p == 0)
            continue;
        const int32_t w = ByteAt(p, 0);
        const int32_t h = ByteAt(p, 1);
        const int32_t offX = ByteAt(p, 2);
        const int32_t offY = ByteAt(p, 3);
        const int32_t ex = e.x;  /* info+0xD0 + 16i: the entry x */
        const int32_t ey = e.y;  /* info+0xD4 + 16i: the entry y */
        const uint32_t cc = e.row;                         /* info+0xCC + 16i: the data pointer */

        /* the scratch copies (listing 18C099xx: 384 bytes, then 64 bytes of the palette row, then 64 bytes of the
         * record row); the palette index is the byte info+0x2CB */
        const uint32_t palette = drawobjects::ObjectRecord::FromWord(f.info)->unknown2CB;
        memcpy(ObjectDrawGlobals::ScaleSource(), reinterpret_cast<const void *>(static_cast<uintptr_t>(cc)), 384);
        memcpy(ObjectDrawGlobals::PaletteCopy(), ObjectDrawGlobals::PaletteRow(palette), 64);
        memcpy(ObjectDrawGlobals::RecordCopy(),
               reinterpret_cast<const void *>(static_cast<uintptr_t>(cc + (palette + 8) * 64)), 64);

        const int32_t xInt = OffsetRound(f.X, Sub32(offX, ex), f.scale);
        const int32_t yInt = OffsetRound(f.Y, Sub32(offY, ey), f.scale);
        const int32_t lx = Add32(Sub32(ex, offX), f.baseOffX);
        const int32_t ty = Add32(Sub32(ey, offY), f.baseOffY);

        if (i == 20 && static_cast<int32_t>(*DwordPtr(f.queueCount)) < 0x1FF) {
            ObjectDrawQueueEntry *const queued = reinterpret_cast<ObjectDrawQueueEntry *>(static_cast<uintptr_t>(f.queue)) + 1;
            queued->kind = -2;
            queued->x = xInt;
            queued->y = yInt;
            queued->stream = drawobjects::ObjectRecord::FromWord(f.info)->shortEntries[20].stream;
            queued->row = drawobjects::ObjectRecord::FromWord(f.info)->shortEntries[20].row;
            queued->shade = (palette << 16) + f.shadeFactor;
            ++*DwordPtr(f.queueCount);
            continue;
        }
        Blit(f, DwordAt(p, 4), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ObjectDrawGlobals::ScaleSource())),
             p + 8, w, h, static_cast<float>(lx), static_cast<float>(ty), 0, 0);
    }
}

/* info+0x50 (the pair with row info+0x54): drawn with flag 0 at the integer position */
void DrawPairFirst(const Frame &f, uint32_t p50)
{
    const int32_t w = SWordAt(p50, 0);
    const int32_t h = SWordAt(p50, 2);
    const int32_t offX = SWordAt(p50, 4);
    const int32_t offY = SWordAt(p50, 6);
    const int32_t lx = Add32(Sub32(drawobjects::ObjectRecord::FromWord(f.info)->scaleX, offX), f.baseOffX);
    const int32_t ty = Add32(Sub32(drawobjects::ObjectRecord::FromWord(f.info)->scaleY, offY), f.baseOffY);
    Blit(f, static_cast<uint32_t>(SWordAt(p50, 10)), drawobjects::ObjectRecord::FromWord(f.info)->pairRow, p50 + 12, w, h, static_cast<float>(lx),
         static_cast<float>(ty), 0, 0);
}

/* info+0x48 (the pair with row info+0x4C), after info+0x50 was drawn: its offsets subtract the +0x50 offsets */
void DrawPairSecond(const Frame &f, uint32_t p48, int32_t offX50, int32_t offY50)
{
    const int32_t w = SWordAt(p48, 0);
    const int32_t h = SWordAt(p48, 2);
    const int32_t offX = SWordAt(p48, 4);
    const int32_t offY = SWordAt(p48, 6);
    const int32_t lx = Add32(Sub32(Sub32(drawobjects::ObjectRecord::FromWord(f.info)->scaleX, offX), offX50), f.baseOffX);
    const int32_t ty = Add32(Sub32(Sub32(drawobjects::ObjectRecord::FromWord(f.info)->scaleY, offY), offY50), f.baseOffY);
    Blit(f, static_cast<uint32_t>(SWordAt(p48, 10)), drawobjects::ObjectRecord::FromWord(f.info)->lastRow, p48 + 12, w, h, static_cast<float>(lx),
         static_cast<float>(ty), 0, 0);
}

/* info+0x68 entries (stride 16: ptr, rowBuf, x, y): the cache helper for each, listing 18C09CB5..18C09DB4 */
void DrawCacheEntries(const Frame &f)
{
    for (uint32_t k = 0; k < 6; ++k) {
        drawobjects::ObjectRecordEntry &e = drawobjects::ObjectRecord::FromWord(f.info)->cacheEntries[k];
        const uint32_t p = e.stream;
        const uint32_t rowBuf = e.row;
        if (p == 0 || rowBuf == 0)
            continue;
        e.stream = 0;
        const int32_t w = SWordAt(p, 0);
        const int32_t h = SWordAt(p, 2);
        const int32_t sx = SWordAt(p, 4);
        const int32_t sy = SWordAt(p, 6);
        const int32_t ex = e.x;
        const int32_t ey = e.y;
        const float xp = OffsetFloat(f.X, Sub32(sx, ex), f.scale);
        const float yp = OffsetFloat(f.Y, Sub32(sy, ey), f.scale);
        if (Culled(xp, yp, w, h))
            continue;
        engine::gfxengine::objectdraw::ObjectDrawCacheEntry::Run(static_cast<uint32_t>(SWordAt(p, 10)),
                                  reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(rowBuf)),
                                  reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(p + 12)), w, h, xp, yp,
                                  f.key, 0, 0, 0);
    }
}

/* the second draw from 0x18C76758 with the table record info+0x16 (listing 18C09DC6..18C09EB2): no strips */
void DrawSecondDraw(const Frame &f)
{
    const uint8_t index = drawobjects::ObjectRecord::FromWord(f.info)->unknown016;
    if (index == 0)
        return;
    const uint16_t *rawRow = ObjectDrawGlobals::RawSourceRow();
    if (rawRow == nullptr)
        return;
    const uint32_t p = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ObjectDrawGlobals::SecondRecord(index)));
    const int32_t w = WordAt(p, 0);
    const int32_t h = WordAt(p, 2);
    const int32_t offX = WordAt(p, 4);
    const int32_t offY = WordAt(p, 6);
    const float xs = OffsetFloat(f.X, offX, f.scale);
    const float ys = OffsetFloat(f.Y, offY, f.scale);
    if (Culled(xs, ys, w, h))
        return;
    engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(rawRow)), p + 12,
                                         WordAt(p, 10), 0x40, static_cast<uint32_t>(w), static_cast<uint32_t>(h),
                                         Bits(xs), Bits(ys), 0, 0xFFFFFFFFu, 0, 0);
}

} /* namespace */

uint8_t CC_CDECL ObjectDrawHardwareSlot3::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t queue, uint32_t queueCount)
{
    const uint32_t row = drawobjects::ObjectRecord::FromWord(info)->data;
    if (row == 0)
        return 0;

    /* the base record: the larger (unsigned) of +0 and +0x58 (listing 18C09250..18C09285) */
    const uint32_t rec1 = drawobjects::ObjectRecord::FromWord(info)->stream;
    const uint32_t rec2 = drawobjects::ObjectRecord::FromWord(info)->firstStream;
    const uint32_t base = rec1 > rec2 ? rec1 : rec2;
    if (base == 0)
        return 0; /* the listing reads the header at 0 here; nothing is drawn */
    const int32_t baseW = SWordAt(base, 0);
    const int32_t baseH = SWordAt(base, 2);
    const int32_t baseOffX = SWordAt(base, 4);
    const int32_t baseOffY = SWordAt(base, 6);
    if (baseW >= 0x200 || baseH >= 0x200) {
        Trace("GFX ENGINE: A building is too big! No rendering!");
        return 0;
    }

    /* 1. the bounding box (listing 18C0923A..18C093EB and the pair 18C093EB..18C09450) */
    int32_t minL = 0;
    int32_t minT = 0;
    int32_t maxR = baseW;
    int32_t maxB = baseH;
    for (uint32_t i = 0; i < 10; ++i) {
        drawobjects::ObjectRecordEntry &e = drawobjects::ObjectRecord::FromWord(info)->entries[i];
        const uint32_t p = e.stream;
        if (p == 0)
            continue;
        const int32_t w = SWordAt(p, 0);
        const int32_t h = SWordAt(p, 2);
        const int32_t offX = SWordAt(p, 4);
        const int32_t offY = SWordAt(p, 6);
        const int32_t l = Add32(Sub32(e.x, offX), baseOffX);
        const int32_t t = Add32(Sub32(e.y, offY), baseOffY);
        if (l < minL) {
            minL = l;
        } else {
            const int32_t r = Add32(l, w);
            if (r > maxR)
                maxR = r;
        }
        if (t < 0) {
            minT = t;
        } else {
            const int32_t b = Add32(t, h);
            if (b > maxB)
                maxB = b;
        }
    }
    for (uint32_t i = 0; i < 21; ++i) {
        drawobjects::ObjectRecordEntry &e = drawobjects::ObjectRecord::FromWord(info)->shortEntries[i];
        const uint32_t p = e.stream;
        if (p == 0)
            continue;
        const int32_t w = ByteAt(p, 0);
        const int32_t h = ByteAt(p, 1);
        const int32_t offX = ByteAt(p, 2);
        const int32_t offY = ByteAt(p, 3);
        const int32_t l = Add32(Sub32(e.x, offX), baseOffX);
        const int32_t t = Add32(Sub32(e.y, offY), baseOffY);
        if (l < minL) {
            minL = l;
        } else {
            const int32_t r = Add32(l, w);
            if (r > maxR)
                maxR = r;
        }
        if (t < 0) {
            minT = t;
        } else {
            const int32_t b = Add32(t, h);
            if (b > maxB)
                maxB = b;
        }
    }
    const uint32_t pair1 = drawobjects::ObjectRecord::FromWord(info)->pairStream;
    if (pair1 != 0) {
        const int32_t w = SWordAt(pair1, 0);
        const int32_t h = SWordAt(pair1, 2);
        const int32_t offX = SWordAt(pair1, 4);
        const int32_t offY = SWordAt(pair1, 6);
        const int32_t l = Add32(Sub32(drawobjects::ObjectRecord::FromWord(info)->scaleX, offX), baseOffX);
        const int32_t t = Add32(Sub32(drawobjects::ObjectRecord::FromWord(info)->scaleY, offY), baseOffY);
        if (l < minL) {
            minL = l;
        } else {
            const int32_t r = Add32(l, w);
            if (r > maxR)
                maxR = r;
        }
        if (t < 0) {
            minT = t;
        } else {
            const int32_t b = Add32(t, h);
            if (b > maxB)
                maxB = b;
        }
    }

    /* 2. the strips and the extents (listing 18C09454..18C0950E) */
    int32_t left = 0;
    int32_t right = 0;
    int32_t top = 0;
    int32_t bottom = 0;
    if (maxR > baseW)
        right = Sub32(maxR, baseW);
    if (maxB > baseH)
        bottom = Sub32(maxB, baseH);
    if (minL < 0)
        left = Sub32(0, minL);
    if (minT < 0)
        top = Sub32(0, minT);
    const int32_t extL = Add32(minL, left);
    const int32_t extR = Add32(maxR, left);
    const int32_t extT = Add32(minT, top);
    const int32_t extB = Add32(maxB, top);
    if (extL < 0 || extT < 0 || extB >= 0x200 || extR >= 0x200) {
        Trace("GFX ENGINE: The building patches exceeds the allowed max size of 512 x 512!");
        Trace("GFX ENGINE: Building won't be rendered!");
        return 0;
    }

    /* 3. the position and the first culls (listing 18C094D0..18C09590) */
    Frame f;
    f.shadeFactor = shadeFactor;
    f.info = info;
    f.queue = queue;
    f.queueCount = queueCount;
    f.row = row;
    f.scale = ObjectDrawGlobals::OffsetScale();
    f.X = static_cast<float>(x >> 16);
    f.Y = static_cast<float>(y >> 16);
    f.baseOffX = baseOffX;
    f.baseOffY = baseOffY;
    f.left = left;
    f.right = right;
    f.top = top;
    f.bottom = bottom;
    f.key = shadeFactor * 0x10101u;

    const float xAdj = OffsetFloat(f.X, Add32(baseOffX, left), f.scale);
    const float yAdj = OffsetFloat(f.Y, Add32(baseOffY, top), f.scale);
    if (Culled(xAdj, yAdj, Sub32(extR, extL), Sub32(extB, extT)))
        return 1;

    /* 4. the second record (listing 18C09596..18C09699) */
    if (rec2 != 0)
        DrawSecondRecord(f, rec2);

    /* 5. the first record (listing 18C0969C..18C09752 and 18C09757..18C09799) */
    const uint32_t mode = drawobjects::ObjectRecord::FromWord(info)->mode;
    if (rec1 != 0) {
        const int32_t w1 = SWordAt(rec1, 0);
        const int32_t h1 = SWordAt(rec1, 2);
        const int32_t offX1 = SWordAt(rec1, 4);
        const int32_t offY1 = SWordAt(rec1, 6);
        const float x1 = OffsetFloat(f.X, Add32(offX1, left), f.scale);
        const float y1 = OffsetFloat(f.Y, Add32(offY1, top), f.scale);
        Blit(f, static_cast<uint32_t>(SWordAt(rec1, 10)), row, rec1 + 12, w1, h1, x1, y1, mode >> 8, 1);

        if (mode == 0) {
            /* 6. the +0x20 group */
            DrawPlainGroup(f, drawobjects::ObjectRecord::FromWord(f.info)->plainStreams20, 4, w1, h1);
            /* 7. queue entry 1 */
            QueueFirst(f, offX1, offY1);
            /* 8. the +0x218 entries */
            DrawRecordEntries(f);
            /* 9. the +0xC8 entries and queue entry 2 */
            DrawScratchEntries(f);
            /* 10. the +0x34 group */
            DrawPlainGroup(f, drawobjects::ObjectRecord::FromWord(f.info)->plainStreams34, 5, w1, h1);
            /* 11. the pairs */
            const uint32_t p50 = drawobjects::ObjectRecord::FromWord(info)->pairStream;
            if (p50 != 0 && drawobjects::ObjectRecord::FromWord(info)->pairRow != 0) {
                DrawPairFirst(f, p50);
                const uint32_t p48 = drawobjects::ObjectRecord::FromWord(info)->lastStream;
                if (p48 != 0 && drawobjects::ObjectRecord::FromWord(info)->lastRow != 0) {
                    DrawPairSecond(f, p48, SWordAt(p50, 4), SWordAt(p50, 6));
                }
            }
        }
    }

    /* 12. the +0x68 cache entries (listing 18C09CB5..18C09DB4) */
    DrawCacheEntries(f);

    /* 13. the second draw (listing 18C09DC6..18C09EB2) */
    DrawSecondDraw(f);
    return 1;
}

} /* namespace engine::gfxengine::objectdraw */
