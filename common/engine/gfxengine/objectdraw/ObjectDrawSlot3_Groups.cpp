/*
 * ObjectDrawSlot3_Groups.cpp - the record groups of GfxEngine.dll 0x18C17350 (listing 18C191F1..18C1D054), the part of
 * the software object draw after the first record. The groups read the object block (info) and draw its records with
 * the same blitter as the first record (ObjectDrawSlot3::Blit). Every group has its own header layout and its own
 * pre-checks; the blit body is written once (DrawPlacement). Names are GUESSES from their use.
 *
 * Groups, in the order the listing runs them (each one's entry listing address, its records and its header):
 *   Info20   18C191F1  info+0x20: 4 record pointers. Record = 12-byte header (u16 w0, u16 w1, u16 hx, u16 hy),
 *                      the stream at +12. Placed at the base left/top (frame). No pre-check, no Scale.
 *            then the queue write (info+0x30 != 0 and *queueCount < 0x1FF): entry at queue: {-1, left16, top16,
 *            info+0x30, info+4, shadeFactor}, ++*queueCount.
 *   Info220  18C19952  info+0x218 + 16*i (10 entries): {stream, row, x, y}. Stream header as above.
 *            left = sar16(round((x - hx) << 16) + frame.x), top likewise from y, hy. Pre-check, then Scale(row, shadeFactor).
 *   InfoC8   18C1A12D  info+0xC8 + 16*i (21 entries): {record, row, x, y}. The record header is 4 bytes
 *            (u8 w0, u8 w1, u8 hx, u8 hy), the stream at +8. Copies first (row -> 0x18C74A40, palette -> 0x18C74BC0,
 *            row -> 0x18C74C00), then Scale(0x18C74A40, shadeFactor). Entry 20 is a queue write, not a draw.
 *   Info34   18C1AA15  info+0x34 + 4*i (5 record pointers), placed at the base left and top = sar16(frame.top16).
 *            Pre-check once for the whole group.
 *   Pairs    18C1B127  info+0x50 (P) and info+0x54 (Q); info+0x48 (R) and info+0x4C (S). Both pairs are skipped
 *                      when P or Q is null (the +0x68 group still runs). P: left = sar16(round((info+0x18 - hx)<<16) + x),
 *                      top from info+0x1C and hy, Scale(Q, shadeFactor). R: left = sar16(left16 - round(hx<<16)), top from
 *                      top16 - round(hy<<16), Scale(S, shadeFactor). A failed pre-check of P still runs R.
 *   Info68   18C1C0C2  info+0x68 + 16*i (6 entries): {record, row, x, y}. The record pointer is cleared (written to 0)
 *                      after the two null checks. Pre-check, then Scale(row, shadeFactor).
 *   Second   18C1C8AC  table 0x18C7631C[info+0x16] (no Scale, source = 0x18C76758). Header as the record (12 bytes).
 *
 * The blit body (DrawPlacement) is the same for every group: the U form (no window) when the placement lies inside
 * the horizontal clip and the C form (window rowMin..rowMax) otherwise; the vertical checks are the ones the listing
 * repeats in both forms. The state the groups read is the GroupFrame, which the mode draw fills from its stack slots.
 */
#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/PixelShade.hpp"
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawQueueEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

/* the buffers and the palette table of the groups (addresses from the listing) */
const uint32_t kRowCopy = GFX_ADDR(S4R_rowScratch);      /* 0x60 dwords copied from the row of an entry, then Scale'd */
const uint32_t kPaletteCopyB = (GFX_ADDR(S4R_rowScratch) + 0x180); /* 0x10 dwords from the palette table at palette * 64 */
const uint32_t kPaletteCopyC = (GFX_ADDR(S4R_rowScratch) + 0x1C0); /* 0x10 dwords from the row of an entry at (palette + 8) * 64 */
const uint32_t kPaletteTable = GFX_ADDR(S4R_playerColours); /* GUESS: palette table, 64 bytes per palette */

template <typename T>
T Mem(uint32_t address)
{
    return *reinterpret_cast<const T *>(static_cast<uintptr_t>(address));
}

template <typename T>
void SetMem(uint32_t address, T value)
{
    *reinterpret_cast<T *>(static_cast<uintptr_t>(address)) = value;
}

const uint8_t *Ptr(uint32_t address)
{
    return reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(address));
}

/* the 32-bit wrapping arithmetic of the listing (no trap) */
int32_t Add32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

int32_t Sub32(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
}

/* shl reg, 16 */
int32_t Shl16(int32_t value)
{
    return static_cast<int32_t>(static_cast<uint32_t>(value) << 16);
}

/* sar reg, 16 */
int32_t Sar16(int32_t value)
{
    return value >> 16;
}

/* fild dword / fmul [OffsetScale] / fistp qword: the low dword, rounded in the FPU's current mode (as the listing) */
int32_t ScaleRound(int32_t value, const float &scale)
{
    const float product = static_cast<float>(static_cast<double>(value) * static_cast<double>(scale));
    return static_cast<int32_t>(__builtin_llrint(static_cast<double>(product)));
}

/* round(value * OffsetScale) of a value already shifted by 16 */
int32_t OffsetRound(int32_t shifted)
{
    return ScaleRound(shifted, ObjectDrawGlobals::OffsetScale());
}

int32_t SizeOf(int32_t index)
{
    return ObjectDrawGlobals::Sizes()[static_cast<uint32_t>(index)];
}

/* PixelShade::Scale on a row address: the row it returns (the listing passes &[ebp-8] and reads it back) */
uint32_t ScaleRow(uint32_t row, int32_t factor)
{
    uint16_t *source = reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(row));
    engine::gfxengine::PixelShade::Scale(&source, factor);
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(source));
}

/* rep movsd: count dwords from src to dst, in order */
void CopyDwords(uint32_t dst, uint32_t src, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i)
        SetMem<uint32_t>(dst + 4 * i, Mem<uint32_t>(src + 4 * i));
}

/* one placed record: its stream, the scaled row, the size indices, the placement in pixels */
struct Placement {
    const uint8_t *stream;
    uint32_t row;
    int32_t w0;
    int32_t w1;
    int32_t width;
    int32_t height;
    int32_t left;
    int32_t top;
};

Placement Make(uint32_t stream, uint32_t row, int32_t w0, int32_t w1, int32_t left, int32_t top)
{
    Placement p;
    p.stream = Ptr(stream);
    p.row = row;
    p.w0 = w0;
    p.w1 = w1;
    p.width = SizeOf(w0);
    p.height = SizeOf(w1);
    p.left = left;
    p.top = top;
    return p;
}

/* the blit body shared by the groups. U form (no window) when the placement is inside the horizontal clip; C form
 * otherwise. The checks are the ones both forms of the listing make before their pixel loop. */
void DrawPlacement(const Placement &p)
{
    const int32_t clipRight = ObjectDrawGlobals::ClipRight();
    const bool clipped = !(p.left >= 0 && Add32(p.left, p.width) < clipRight);
    if (p.top >= ObjectDrawGlobals::ClipBottom() || Add32(p.top, p.height) < 0)
        return;
    if (clipped && (p.left >= clipRight || Add32(p.left, p.width) < 0))
        return;

    ObjectDrawSlot3::Blit b = {};
    b.clipped = clipped;
    b.dither = false;
    b.rowBuf = reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(p.row));
    b.srcCols = p.w0;
    b.step = *ObjectDrawGlobals::Step();
    b.fracStart = ObjectDrawGlobals::FracStart();
    b.pitch = ObjectDrawGlobals::Pitch();
    b.rowBytes = ObjectDrawGlobals::RowBytes();
    b.clipMin = ObjectDrawGlobals::SurfaceMin();
    b.clipMax = ObjectDrawGlobals::SurfaceMax();
    b.yRow = p.top;
    b.cols = p.w0;
    b.ofs = p.left;
    b.rowBase = ObjectDrawGlobals::SurfaceBase() + static_cast<uint32_t>(p.top - 1) * static_cast<uint32_t>(b.pitch);
    b.dst = b.rowBase + static_cast<uint32_t>(p.left) * 2;
    b.savedDst = b.dst;
    b.in = p.stream;
    b.savedIn = b.in;
    b.savedRowOfs = 0;
    b.savedCols = p.w0;
    b.savedAccOfs = b.fracStart;
    b.savedAcc = b.fracStart;
    b.Execute();
}

/* info+0x20: four record pointers (a null one is skipped), placed at the base left and top. Then the queue write. */
void DrawGroup20(const ObjectDrawSlot3::GroupFrame &f)
{
    for (uint32_t i = 0; i < 4; ++i) {
        const uint32_t rec = drawobjects::ObjectRecord::FromWord(f.info)->plainStreams20[i];
        if (rec == 0)
            continue;
        DrawPlacement(Make(rec + 12, f.row, f.w0, f.w1, f.left, f.top));
    }

    if (drawobjects::ObjectRecord::FromWord(f.info)->queuedStream != 0 && static_cast<int32_t>(Mem<uint32_t>(f.queueCount)) < 0x1FF) {
        ObjectDrawQueueEntry *const queued = reinterpret_cast<ObjectDrawQueueEntry *>(static_cast<uintptr_t>(f.queue));
        queued->kind = -1;
        queued->x = f.left16;
        queued->y = f.top16;
        queued->stream = drawobjects::ObjectRecord::FromWord(f.info)->queuedStream;
        queued->row = drawobjects::ObjectRecord::FromWord(f.info)->data;
        queued->shade = f.shadeFactor;
        SetMem<int32_t>(f.queueCount, Mem<int32_t>(f.queueCount) + 1);
    }
}

/* info+0x218 + 16*i (10 entries): {stream, row, x, y}. The entry's own x and y are placed by the header. */
void DrawGroup220(const ObjectDrawSlot3::GroupFrame &f)
{
    for (uint32_t i = 0; i < 10; ++i) {
        drawobjects::ObjectRecordEntry &entry = drawobjects::ObjectRecord::FromWord(f.info)->entries[i];
        const uint32_t stream = entry.stream;
        if (stream == 0)
            continue;
        const uint32_t row = entry.row;
        const uint32_t w0 = Mem<uint16_t>(stream);
        const uint32_t w1 = Mem<uint16_t>(stream + 2);
        const int32_t hx = Mem<uint16_t>(stream + 4);
        const int32_t hy = Mem<uint16_t>(stream + 6);
        const int32_t left = Sar16(Add32(OffsetRound(Shl16(Sub32(entry.x, hx))), f.x));
        const int32_t top = Sar16(Add32(OffsetRound(Shl16(Sub32(entry.y, hy))), f.y));

        /* pre-check (listing 18C199DC..18C19A0F), then Scale */
        if (left > ObjectDrawGlobals::ClipRight() || top > ObjectDrawGlobals::ClipBottom())
            continue;
        if (Add32(left, SizeOf(static_cast<int32_t>(w0))) < ObjectDrawGlobals::ClipLeft())
            continue;
        if (Add32(top, SizeOf(static_cast<int32_t>(w1))) < 0)
            continue;
        const uint32_t scaled = ScaleRow(row, static_cast<int32_t>(f.shadeFactor));
        DrawPlacement(Make(stream + 12, scaled, static_cast<int32_t>(w0), static_cast<int32_t>(w1), left, top));
    }
}

/* info+0xC8 + 16*i (21 entries): {record, row, x, y}; the header is 4 bytes, the stream at +8 (listing 18C1A12D).
 * The copies and the Scale happen before the pre-checks; entry 20 queues instead of drawing. */
void DrawGroupC8(const ObjectDrawSlot3::GroupFrame &f)
{
    for (uint32_t i = 0; i < 21; ++i) {
        drawobjects::ObjectRecordEntry &entry = drawobjects::ObjectRecord::FromWord(f.info)->shortEntries[i];
        const uint32_t rec = entry.stream;
        if (rec == 0)
            continue;
        const uint32_t w0 = Mem<uint8_t>(rec);
        const uint32_t w1 = Mem<uint8_t>(rec + 1);
        const int32_t hx = Mem<uint8_t>(rec + 2);
        const int32_t hy = Mem<uint8_t>(rec + 3);
        const uint32_t row = entry.row;
        const int32_t left = Sar16(Add32(OffsetRound(Shl16(Sub32(entry.x, hx))), f.x));
        const int32_t top = Sar16(Add32(OffsetRound(Shl16(Sub32(entry.y, hy))), f.y));
        const uint32_t palette = drawobjects::ObjectRecord::FromWord(f.info)->unknown2CB;

        CopyDwords(kRowCopy, row, 0x60);
        CopyDwords(kPaletteCopyB, kPaletteTable + palette * 64, 0x10);
        CopyDwords(kPaletteCopyC, row + (palette + 8) * 64, 0x10);
        const uint32_t scaled = ScaleRow(kRowCopy, static_cast<int32_t>(f.shadeFactor));

        if (left > ObjectDrawGlobals::ClipRight() || top > ObjectDrawGlobals::ClipBottom())
            continue;
        if (Add32(left, SizeOf(static_cast<int32_t>(w0))) < ObjectDrawGlobals::ClipLeft())
            continue;
        if (Add32(top, SizeOf(static_cast<int32_t>(w1))) < 0)
            continue;

        if (i == 20 && static_cast<int32_t>(Mem<uint32_t>(f.queueCount)) < 0x1FF) {
            ObjectDrawQueueEntry *const queued = reinterpret_cast<ObjectDrawQueueEntry *>(static_cast<uintptr_t>(f.queue)) + 1;
            queued->kind = -2;
            queued->x = left;
            queued->y = top;
            queued->stream = drawobjects::ObjectRecord::FromWord(f.info)->shortEntries[20].stream;
            queued->row = drawobjects::ObjectRecord::FromWord(f.info)->shortEntries[20].row;
            queued->shade = (palette << 16) + f.shadeFactor;
            SetMem<int32_t>(f.queueCount, Mem<int32_t>(f.queueCount) + 1);
            continue;
        }
        DrawPlacement(Make(rec + 8, scaled, static_cast<int32_t>(w0), static_cast<int32_t>(w1), left, top));
    }
}

/* info+0x34 + 4*i (5 record pointers) at the base left and top = sar16(top16). One pre-check for the group. */
void DrawGroup34(const ObjectDrawSlot3::GroupFrame &f)
{
    const int32_t top = Sar16(f.top16);
    if (f.left > ObjectDrawGlobals::ClipRight() || top > ObjectDrawGlobals::ClipBottom())
        return;
    if (Add32(SizeOf(f.w0), f.left) < ObjectDrawGlobals::ClipLeft())
        return;
    if (Add32(SizeOf(f.w1), top) < 0)
        return;

    for (uint32_t i = 0; i < 5; ++i) {
        const uint32_t rec = drawobjects::ObjectRecord::FromWord(f.info)->plainStreams34[i];
        if (rec == 0)
            continue;
        DrawPlacement(Make(rec + 12, f.row, f.w0, f.w1, f.left, top));
    }
}

/* info+0x50/+0x54 and info+0x48/+0x4C (listing 18C1B127..18C1C0C2). Both pairs need P and Q; the +0x48 pair is
 * still drawn when the +0x50 pair fails its pre-check (listing 18C1B909/18C1B90C). */
void DrawPairs(const ObjectDrawSlot3::GroupFrame &f)
{
    const uint32_t p = drawobjects::ObjectRecord::FromWord(f.info)->pairStream;
    if (p == 0 || drawobjects::ObjectRecord::FromWord(f.info)->pairRow == 0)
        return;

    const uint32_t w0 = Mem<uint16_t>(p);
    const uint32_t w1 = Mem<uint16_t>(p + 2);
    const int32_t hx = Mem<uint16_t>(p + 4);
    const int32_t hy = Mem<uint16_t>(p + 6);
    const int32_t left16 = Add32(OffsetRound(Shl16(Sub32(drawobjects::ObjectRecord::FromWord(f.info)->scaleX, hx))), f.x);
    const int32_t top16 = Add32(OffsetRound(Shl16(Sub32(drawobjects::ObjectRecord::FromWord(f.info)->scaleY, hy))), f.y);
    const int32_t left = Sar16(left16);
    const int32_t top = Sar16(top16);

    if (!(left > ObjectDrawGlobals::ClipRight() || top > ObjectDrawGlobals::ClipBottom() ||
          Add32(SizeOf(static_cast<int32_t>(w0)), left) < ObjectDrawGlobals::ClipLeft() ||
          Add32(SizeOf(static_cast<int32_t>(w1)), top) < 0)) {
        const uint32_t scaled = ScaleRow(drawobjects::ObjectRecord::FromWord(f.info)->pairRow, static_cast<int32_t>(f.shadeFactor));
        DrawPlacement(Make(p + 12, scaled, static_cast<int32_t>(w0), static_cast<int32_t>(w1), left, top));
    }

    /* +0x48 pair, placed from the 16.16 position of the +0x50 pair */
    const uint32_t q = drawobjects::ObjectRecord::FromWord(f.info)->lastStream;
    const uint32_t s = drawobjects::ObjectRecord::FromWord(f.info)->lastRow;
    if (q == 0 || s == 0)
        return;
    const uint32_t wq0 = Mem<uint16_t>(q);
    const uint32_t wq1 = Mem<uint16_t>(q + 2);
    const int32_t qx = Mem<uint16_t>(q + 4);
    const int32_t qy = Mem<uint16_t>(q + 6);
    const int32_t left2 = Sar16(Sub32(left16, OffsetRound(Shl16(qx))));
    const int32_t top2 = Sar16(Sub32(top16, OffsetRound(Shl16(qy))));

    if (left2 > ObjectDrawGlobals::ClipRight() || top2 > ObjectDrawGlobals::ClipBottom() ||
        Add32(SizeOf(static_cast<int32_t>(wq0)), left2) < ObjectDrawGlobals::ClipLeft() ||
        Add32(SizeOf(static_cast<int32_t>(wq1)), top2) < 0)
        return;
    const uint32_t scaled = ScaleRow(s, static_cast<int32_t>(f.shadeFactor));
    DrawPlacement(Make(q + 12, scaled, static_cast<int32_t>(wq0), static_cast<int32_t>(wq1), left2, top2));
}

/* info+0x68 + 16*i (6 entries): {record, row, x, y}. The record pointer is cleared after the null checks. */
void DrawGroup68(const ObjectDrawSlot3::GroupFrame &f)
{
    for (uint32_t i = 0; i < 6; ++i) {
        drawobjects::ObjectRecordEntry &entry = drawobjects::ObjectRecord::FromWord(f.info)->cacheEntries[i];
        const uint32_t rec = entry.stream;
        if (rec == 0)
            continue;
        const uint32_t row = entry.row;
        if (row == 0)
            continue;
        entry.stream = 0;

        const uint32_t w0 = Mem<uint16_t>(rec);
        const uint32_t w1 = Mem<uint16_t>(rec + 2);
        const int32_t hx = Mem<uint16_t>(rec + 4);
        const int32_t hy = Mem<uint16_t>(rec + 6);
        const int32_t left = Sar16(Add32(OffsetRound(Shl16(Sub32(entry.x, hx))), f.x));
        const int32_t top = Sar16(Add32(OffsetRound(Shl16(Sub32(entry.y, hy))), f.y));

        if (left > ObjectDrawGlobals::ClipRight() || top > ObjectDrawGlobals::ClipBottom())
            continue;
        if (Add32(SizeOf(static_cast<int32_t>(w0)), left) < ObjectDrawGlobals::ClipLeft())
            continue;
        if (Add32(SizeOf(static_cast<int32_t>(w1)), top) < 0)
            continue;
        const uint32_t scaled = ScaleRow(row, static_cast<int32_t>(f.shadeFactor));
        DrawPlacement(Make(rec + 12, scaled, static_cast<int32_t>(w0), static_cast<int32_t>(w1), left, top));
    }
}

/* the second draw: table 0x18C7631C[info+0x16], source = the raw row 0x18C76758, no Scale (listing 18C1C8AC) */
void DrawSecond(const ObjectDrawSlot3::GroupFrame &f)
{
    const uint32_t index = drawobjects::ObjectRecord::FromWord(f.info)->unknown016;
    if (index == 0)
        return;
    const uint32_t raw = Mem<uint32_t>((GFX_ADDR(S4R_engineCallbacks) + 0x1C));
    if (raw == 0)
        return;
    const uint32_t p = Mem<uint32_t>(GFX_ADDR(S4R_accessoryIcons) + 4 * index);

    const uint32_t w0 = Mem<uint16_t>(p);
    const uint32_t w1 = Mem<uint16_t>(p + 2);
    const int32_t hx = Mem<uint16_t>(p + 4);
    const int32_t hy = Mem<uint16_t>(p + 6);
    const int32_t left = Sar16(Sub32(f.x, OffsetRound(Shl16(hx))));
    const int32_t top = Sar16(Sub32(f.y, OffsetRound(Shl16(hy))));

    if (left > ObjectDrawGlobals::ClipRight() || top > ObjectDrawGlobals::ClipBottom())
        return;
    if (Add32(SizeOf(static_cast<int32_t>(w0)), left) < ObjectDrawGlobals::ClipLeft())
        return;
    if (Add32(SizeOf(static_cast<int32_t>(w1)), top) < 0)
        return;
    DrawPlacement(Make(p + 12, raw, static_cast<int32_t>(w0), static_cast<int32_t>(w1), left, top));
}

} /* namespace */

void ObjectDrawSlot3::DrawGroups(GroupStage from, const GroupFrame &frame)
{
    if (from == GroupStage::Second) {
        DrawSecond(frame);
        return;
    }
    if (from == GroupStage::Info20)
        DrawGroup20(frame);
    DrawGroup220(frame);
    DrawGroupC8(frame);
    DrawGroup34(frame);
    DrawPairs(frame);
    DrawGroup68(frame);
    DrawSecond(frame);
}

} /* namespace engine::gfxengine::objectdraw */
