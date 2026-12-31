/*
 * ObjectDrawHardwareSlot0.cpp - the hardware object draw at GfxEngine.dll 0x18C08C50 (ObjectDrawHardwareSlot0.hpp).
 *
 * The info block (cdecl, fourth argument): the stream pointer at +0 (taken and cleared), a data block at +4, flags at +0x14 (list B),
 * +0x15 (list C), +0x16 (list A) and the palette index at +0x2CB. x and y are 16.16 values; the draw uses x >> 16
 * (sar) and y >> 16.
 *
 * Steps, as the listing does them:
 *   1. data == 0: return 0 (nothing is changed). Otherwise the stream is taken (+0 is cleared).
 *   2. stream != 0: copy 0x180 bytes of data to 0x18C74A40, 64 bytes of palette row (0x18C737E0 + palette * 64) to
 *      0x18C74BC0, and 64 bytes of data + (palette + 8) * 64 to 0x18C74C00.
 *      The header bytes b0..b3 of the stream give cols = b0, rows = b1 and the float offsets
 *      xs = xi - b2 * ScaleFactor and ys = yi - b3 * ScaleFactor.
 *      The draw runs when xs <= 800 and ys <= 600 (the clip limits, 0x18C38FD8 / 0x18C38FDC), when
 *      extent[b0] + xs >= 0 (the int bound 0x18C39028) and extent[b1] + ys >= 0.0 (the float bound 0x18C336C8).
 *      It calls ObjectDrawCacheEntry::Run(key, scratch row, stream + 8, cols, rows, xs, ys, shadeFactor * 0x10101, 0,
 *      flags, 0), with key = palette * 1000000 + the dword at stream + 4, and flags = 0x40 when ScaleFactor is below
 *      0x18C331BC (1.0 in the original), else 0.
 *   3. The three queues: list A (flag +0x16, record table at 0x18C75460, count 0x18C74234), list B (+0x14, records at
 *      0x18C75B20, count 0x18C7630C), list C (+0x15, records at 0x18C73A4C, count 0x18C76308). A queued flag's record
 *      is looked up in the table at 0x18C7631C; its two header words give the float offsets, which pass the same tests.
 *   4. Return 1.
 *
 * The record writes keep the listing's order: list B and C store the count before their last words. Those words can
 * lie on the other count (the 101st and 521st entry), so the order is kept on purpose.
 *
 * GUESS: the names of the record fields and the queues. The listing has the same x87 sequences, written as inline asm;
 * the subtraction is the byte encoding DE E9 (fsubp st(1), st(1) = st(1) - st(0), pop), which is the listing's.
 */
#include <string.h>
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot0Globals.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0Globals.hpp"

namespace engine::gfxengine::objectdraw {

namespace {
/* the clip limits of the draw and the queues (0x18C38FD8, 0x18C38FDC, 0x18C39028) as the compares read them */
double ClipRightD() { return static_cast<double>(ObjectDrawSlot0Globals::ClipRight()); }
double ClipBottomD() { return static_cast<double>(ObjectDrawSlot0Globals::ClipBottom()); }
int32_t ClipLeftInt() { return ObjectDrawSlot0Globals::ClipLeft(); }
} /* namespace */

float ObjectDrawHardwareSlot0::Offset(int32_t pos, int32_t units)
{
    float result;
    const float scale = ObjectDrawSlot0Globals::ScaleFactor();
    /* fild pos; fild units; fmul scale; fsubp st(1); fstp result */
    __asm__ volatile("fildl  %[pos]\n\t"
                     "fildl  %[units]\n\t"
                     "fmuls  %[scale]\n\t"
                     ".byte  0xDE, 0xE9\n\t"
                     "fstps  %[out]\n\t"
                     : [out] "=m"(result)
                     : [pos] "m"(pos), [units] "m"(units), [scale] "m"(scale)
                     : "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

bool ObjectDrawHardwareSlot0::SumBelowInt(int32_t extent, float offset, int32_t bound)
{
    uint16_t status;
    /* fild extent; fadd offset; ficomp bound; fnstsw: C0 is set when the sum is below the bound */
    __asm__ volatile("fildl  %[extent]\n\t"
                     "fadds  %[offset]\n\t"
                     "ficompl %[bound]\n\t"
                     "fnstsw %%ax\n\t"
                     "movw   %%ax, %[status]\n\t"
                     : [status] "=m"(status)
                     : [extent] "m"(extent), [offset] "m"(offset), [bound] "m"(bound)
                     : "ax", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return (status & 0x0100u) != 0;
}

bool ObjectDrawHardwareSlot0::SumBelowFloat(int32_t extent, float offset, float bound)
{
    uint16_t status;
    /* fild extent; fadd offset; fcomp bound; fnstsw: C0 is set when the sum is below the bound */
    __asm__ volatile("fildl  %[extent]\n\t"
                     "fadds  %[offset]\n\t"
                     "fcomps %[bound]\n\t"
                     "fnstsw %%ax\n\t"
                     "movw   %%ax, %[status]\n\t"
                     : [status] "=m"(status)
                     : [extent] "m"(extent), [offset] "m"(offset), [bound] "m"(bound)
                     : "ax", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return (status & 0x0100u) != 0;
}

int32_t ObjectDrawHardwareSlot0::RoundLow(float value)
{
    int64_t rounded;
    /* fld value; fistp qword: rounded by the FPU control word, the caller keeps the low dword */
    __asm__ volatile("flds   %[v]\n\t"
                     "fistpll %[r]\n\t"
                     : [r] "=m"(rounded)
                     : [v] "m"(value)
                     : "st");
    return static_cast<int32_t>(rounded);
}

/* ---- the entry: 0x18C08C50 ---- */
uint8_t CC_CDECL ObjectDrawHardwareSlot0::Run(uint32_t shadeFactor, int32_t x, int32_t y, uint32_t info, uint32_t unusedFifth, uint32_t unusedSixth)
{
    (void)unusedFifth;
    (void)unusedSixth;
    Info *s = reinterpret_cast<Info *>(static_cast<uintptr_t>(info));
    if (s->data == 0)
        return 0;
    const uint32_t stream = s->stream;
    s->stream = 0;
    const int32_t xi = x >> 16; /* sar */
    const int32_t yi = y >> 16;

    if (stream != 0) {
        const uint8_t *data = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(s->data));
        const uint8_t *rec = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(stream));
        const uint32_t palette = s->palette;
        memcpy(ObjectDrawSlot0Globals::ScratchRow(), data, 0x180);
        memcpy(ObjectDrawSlot0Globals::ScratchPalette(), ObjectDrawSlot0Globals::PaletteEntry(palette), 64);
        memcpy(ObjectDrawSlot0Globals::ScratchTable(), data + (palette + 8) * 64, 64);

        const uint8_t b0 = rec[0];
        const uint8_t b1 = rec[1];
        const uint8_t b2 = rec[2];
        const uint8_t b3 = rec[3];
        const float xs = Offset(xi, b2);
        const float ys = Offset(yi, b3);
        const int32_t *extent = ObjectDrawSlot0Globals::ExtentTable();
        const bool rejected = static_cast<double>(xs) > ClipRightD() || static_cast<double>(ys) > ClipBottomD() ||
                              SumBelowInt(extent[b0], xs, ClipLeftInt()) ||
                              SumBelowFloat(extent[b1], ys, ObjectDrawHardwareSlot0Globals::LowerBound());
        if (!rejected) {
            uint32_t tail;
            memcpy(&tail, rec + 4, 4); /* the dword after the four header bytes */
            const uint32_t key = palette * 1000000u + tail;
            const uint32_t drawFlags =
                ObjectDrawSlot0Globals::ScaleFactor() < ObjectDrawHardwareSlot0Globals::SizeLimit() ? 0x40u : 0u;
            const uint32_t recordKey = shadeFactor * 0x10101u;
            engine::gfxengine::objectdraw::ObjectDrawCacheEntry::Run(key, reinterpret_cast<uint16_t *>(ObjectDrawSlot0Globals::ScratchRow()),
                                      rec + 8, b0, b1, xs, ys, recordKey, 0, static_cast<uint8_t>(drawFlags), 0);
        }
    }
    QueueA(s, xi, yi);
    QueueB(s, xi, yi);
    QueueC(s, xi, yi);
    return 1;
}

/* ---- list A: the flag at +0x16 (listing 0x18C08DF1 .. 0x18C08EE7) ---- */
void ObjectDrawHardwareSlot0::QueueA(Info *s, int32_t x, int32_t y)
{
    if (s->listAFlag == 0)
        return;
    const uint32_t index = s->listAFlag;
    uint16_t *p = ObjectDrawSlot0Globals::Record(index);
    s->listAFlag = 0;
    const float xs = Offset(x, p[2]);
    const float ys = Offset(y, p[3]);
    if (static_cast<double>(xs) > ClipRightD() || static_cast<double>(ys) > ClipBottomD())
        return;
    if (SumBelowInt(ObjectDrawSlot0Globals::ExtentTable()[p[0]], xs, ClipLeftInt()))
        return;
    if (SumBelowFloat(ObjectDrawSlot0Globals::ExtentTable()[p[1]], ys, ObjectDrawHardwareSlot0Globals::LowerBound()))
        return;
    const uint32_t n = ObjectDrawSlot0Globals::ListACount();
    int32_t *record = ObjectDrawSlot0Globals::ListARecord(n);
    record[0] = RoundLow(xs);
    ObjectDrawSlot0Globals::ListACount() = n + 1;
    record[1] = RoundLow(ys);
    record[2] = static_cast<int32_t>(index);
}

/* ---- list B: the flag at +0x14 (listing 0x18C08EE7 .. 0x18C08FF0) ---- */
void ObjectDrawHardwareSlot0::QueueB(Info *s, int32_t x, int32_t y)
{
    if (s->listBFlag == 0)
        return;
    const uint32_t index = s->listBFlag;
    uint16_t *p = ObjectDrawSlot0Globals::Record(index);
    s->listBFlag = 0;
    const float xs = Offset(x, p[2]);
    const float ys = Offset(y, p[3]);
    if (static_cast<double>(xs) > ClipRightD() || static_cast<double>(ys) > ClipBottomD())
        return;
    if (SumBelowInt(ObjectDrawSlot0Globals::ExtentTable()[p[0]], xs, ClipLeftInt()))
        return;
    if (SumBelowFloat(ObjectDrawSlot0Globals::ExtentTable()[p[1]], ys, ObjectDrawHardwareSlot0Globals::LowerBound()))
        return;
    const uint32_t n = ObjectDrawSlot0Globals::ListBCount();
    int32_t *record = ObjectDrawSlot0Globals::ListBRecord(n);
    record[0] = RoundLow(xs);
    ObjectDrawSlot0Globals::ListBCount() = n + 1;
    record[1] = RoundLow(ys);
    record[2] = static_cast<int32_t>(p[0]);
    record[3] = static_cast<int32_t>(p[1]);
    record[4] = static_cast<int32_t>(uintptr_t(p + 3));
}

/* ---- list C: the flag at +0x15 (listing 0x18C08FF0 .. 0x18C090F7) ---- */
void ObjectDrawHardwareSlot0::QueueC(Info *s, int32_t x, int32_t y)
{
    if (s->listCFlag == 0)
        return;
    const uint32_t index = s->listCFlag;
    uint16_t *p = ObjectDrawSlot0Globals::Record(index);
    s->listCFlag = 0;
    const float xs = Offset(x, p[2]);
    const float ys = Offset(y, p[3]);
    if (static_cast<double>(xs) > ClipRightD() || static_cast<double>(ys) > ClipBottomD())
        return;
    if (SumBelowInt(ObjectDrawSlot0Globals::ExtentTable()[p[0]], xs, ClipLeftInt()))
        return;
    if (SumBelowFloat(ObjectDrawSlot0Globals::ExtentTable()[p[1]], ys, ObjectDrawHardwareSlot0Globals::LowerBound()))
        return;
    const uint32_t n = ObjectDrawSlot0Globals::ListCCount();
    int32_t *record = ObjectDrawSlot0Globals::ListCRecord(n);
    record[0] = RoundLow(xs);
    ObjectDrawSlot0Globals::ListCCount() = n + 1;
    record[1] = RoundLow(ys);
    record[2] = static_cast<int32_t>(p[0]);
    record[3] = static_cast<int32_t>(p[1]);
    record[4] = static_cast<int32_t>(uintptr_t(p + 3));
}

} /* namespace engine::gfxengine::objectdraw */
