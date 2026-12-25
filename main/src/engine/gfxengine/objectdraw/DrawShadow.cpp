/*
 * DrawShadow.cpp - see DrawShadow.hpp. The original is kept callable through a trampoline: a copy of its prologue
 * followed by a jump back behind it, so the check works while the hook is installed.
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/objectdraw/DrawShadow.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot6.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot4.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

struct ProcInfo {
    uint32_t addr;       /* original entry */
    uint32_t prologue;   /* whole instructions covering at least 5 bytes (all position independent) */
    uint8_t head[5];     /* the first bytes, which the hook overwrites */
    ObjectDrawProc port; /* NULL while the slot is not ported: the original runs (the check then compares it with itself) */
};

ProcInfo sProcs[DrawShadow::kProcCount] = {
    {0x18C160A0, 6, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, ObjectDrawSlot0::Run},
    {0x18C1D060, 6, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, ObjectDrawSlot1::Run},
    {0x18C1EF70, 6, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, ObjectDrawSlot2::Run},
    {0x18C17350, 9, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, ObjectDrawSlot3::Run},
    {0x18C1E790, 6, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, ObjectDrawSlot4::Run},
    {0x18C22550, 6, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, ObjectDrawSlot5::Run},
    {0x18C16B70, 6, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, ObjectDrawSlot6::Run},
};

/* the data sections of GfxEngine.dll (.data with its zero part) */
constexpr uint32_t kDataBegin = 0x18C38000, kDataEnd = 0x18CB8000;
/* the scratch variables of the blitters: restored between the runs, not compared (only the draws themselves use them) */
constexpr uint32_t kScratchBegin = 0x18CB7D90, kScratchEnd = 0x18CB7E60;
/* the clip limits of the destination surface (first and behind-last byte) */
constexpr uint32_t kSurfaceLow = 0x18C76724, kSurfaceHigh = 0x18C7672C, kSurfacePitch = 0x18C76720;
constexpr uint32_t kMaxSurface = 0x2000000;
/* the object record some draws take as their info argument (others take an index there): they write it, e.g. they
 * clear the sprite pointer they have consumed */
constexpr uint32_t kRecordSize = 0x2D0;
/* slot 3 appends to a list on its caller's stack: a5 is the next free entry (0x18 bytes, at most two are written), a6 the
 * entry count. Both are put back between the runs, or the count rises twice and the caller reads an unfilled entry */
constexpr int kListSlot = 3;
constexpr uint32_t kListBytes = 2 * 0x18;

uint32_t RecordBytes(uint32_t address)
{
    MEMORY_BASIC_INFORMATION m;
    if (address < 0x10000 || (address >= kDataBegin && address < kDataEnd) ||
        VirtualQuery((const void *)(uintptr_t)address, &m, sizeof m) == 0 || m.State != MEM_COMMIT ||
        !(m.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (m.Protect & PAGE_GUARD))
        return 0;
    const uint32_t left = (uint32_t)(uintptr_t)m.BaseAddress + (uint32_t)m.RegionSize - address;
    return left < kRecordSize ? left : kRecordSize;
}

ObjectDrawProc Original(int slot)
{
    static ObjectDrawProc tramp[DrawShadow::kProcCount];
    if (tramp[slot] == NULL) {
        const ProcInfo &p = sProcs[slot];
        uint8_t *code = (uint8_t *)VirtualAlloc(NULL, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        memcpy(code, p.head, 5);
        memcpy(code + 5, (const void *)(p.addr + 5), p.prologue - 5);
        code[p.prologue] = 0xE9;
        const int32_t rel = (int32_t)(p.addr + p.prologue - (uint32_t)(uintptr_t)(code + p.prologue + 5));
        memcpy(code + p.prologue + 1, &rel, 4);
        FlushInstructionCache(GetCurrentProcess(), code, 32);
        tramp[slot] = (ObjectDrawProc)code;
    }
    return tramp[slot];
}

/* S4REBUILD_DRAWDIFF: 0 = off, N = every Nth call of each slot is compared */
uint32_t Interval()
{
    static int32_t interval = -1;
    if (interval < 0) {
        char text[16] = {};
        GetEnvironmentVariableA("S4REBUILD_DRAWDIFF", text, sizeof text);
        interval = 0;
        for (const char *c = text; *c >= '0' && *c <= '9'; c++)
            interval = interval * 10 + (*c - '0');
    }
    return (uint32_t)interval;
}

/* S4REBUILD_DRAWDIFF_SLOT: compare only this slot (all when unset). The comparison is slow, so a game that compares every
 * slot reaches far fewer calls of the rare ones */
bool Compared(int slot)
{
    static int32_t only = -2;
    if (only == -2) {
        char text[8] = {};
        GetEnvironmentVariableA("S4REBUILD_DRAWDIFF_SLOT", text, sizeof text);
        only = (*text >= '0' && *text <= '6') ? *text - '0' : -1;
    }
    return only < 0 || only == slot;
}

struct SlotStats { uint32_t calls, compared, mismatches, changed; };
SlotStats sStats[DrawShadow::kProcCount];

struct Buffers { uint8_t *before, *after; uint32_t size; };

bool Reserve(Buffers &b, uint32_t size)
{
    if (size <= b.size)
        return true;
    b.before = (uint8_t *)VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    b.after = (uint8_t *)VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    b.size = (b.before && b.after) ? size : 0;
    return b.size != 0;
}

/* compares [live, live+size) with the original's result; returns the first differing offset or size */
uint32_t FirstDifference(const uint8_t *live, const uint8_t *expected, uint32_t size, uint32_t skipBegin, uint32_t skipEnd)
{
    for (uint32_t i = 0; i < size; i++)
        if (live[i] != expected[i] && !(i >= skipBegin && i < skipEnd))
            return i;
    return size;
}

/* rows outside the clip limits that are compared too, so that a port that clips wrongly is seen */
constexpr uint32_t kGuardRows = 64;

uint32_t CommittedAround(uint8_t *&low, uint8_t *high, uint32_t margin)
{
    MEMORY_BASIC_INFORMATION m;
    if (VirtualQuery(low, &m, sizeof m) != 0 && (uint32_t)(low - (uint8_t *)m.BaseAddress) >= margin)
        low -= margin;
    if (VirtualQuery(high - 1, &m, sizeof m) != 0 &&
        (uint32_t)((uint8_t *)m.BaseAddress + m.RegionSize - high) >= margin)
        high += margin;
    return (uint32_t)(high - low);
}

uint8_t Compare(int slot, uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6)
{
    static Buffers data, surface;
    SlotStats &s = sStats[slot];
    uint8_t *low = *(uint8_t **)kSurfaceLow;
    uint8_t *const high = *(uint8_t **)kSurfaceHigh;
    const uint32_t dataSize = kDataEnd - kDataBegin;
    const uint32_t margin = kGuardRows * *(uint32_t *)kSurfacePitch;
    const uint32_t surfaceSize = (high > low && (uint32_t)(high - low) <= kMaxSurface / 2 && margin <= kMaxSurface / 8)
                                     ? CommittedAround(low, high, margin)
                                     : 0;
    if (surfaceSize == 0 || !Reserve(data, dataSize) || !Reserve(surface, kMaxSurface))
        return sProcs[slot].port(a1, x, y, info, a5, a6);
    uint8_t *const live = (uint8_t *)kDataBegin;
    memcpy(data.before, live, dataSize);
    memcpy(surface.before, low, surfaceSize);
    uint8_t *const record = (uint8_t *)(uintptr_t)info;
    const uint32_t recordSize = RecordBytes(info);
    uint8_t recordBefore[kRecordSize], recordAfter[kRecordSize];
    memcpy(recordBefore, record, recordSize);
    uint8_t *const list = (uint8_t *)(uintptr_t)a5;
    uint32_t *const count = (uint32_t *)(uintptr_t)a6;
    const uint32_t listSize = (slot == kListSlot) ? kListBytes : 0;
    uint8_t listBefore[kListBytes], listAfter[kListBytes];
    uint32_t countBefore = 0, countAfter = 0;
    if (listSize != 0) {
        memcpy(listBefore, list, listSize);
        countBefore = *count;
    }

    const uint8_t expectedResult = Original(slot)(a1, x, y, info, a5, a6);
    memcpy(data.after, live, dataSize);
    memcpy(surface.after, low, surfaceSize);
    memcpy(recordAfter, record, recordSize);
    if (listSize != 0) {
        memcpy(listAfter, list, listSize);
        countAfter = *count;
        memcpy(list, listBefore, listSize);
        *count = countBefore;
    }
    if (memcmp(surface.after, surface.before, surfaceSize) != 0)
        s.changed++;

    memcpy(live, data.before, dataSize);
    memcpy(low, surface.before, surfaceSize);
    memcpy(record, recordBefore, recordSize);
    const uint8_t result = sProcs[slot].port(a1, x, y, info, a5, a6);

    const uint32_t listAt = listSize != 0 ? FirstDifference(list, listAfter, listSize, 0, 0) : 0;
    const bool listDiffers = listSize != 0 && (listAt != listSize || *count != countAfter);

    s.compared++;
    const uint32_t dataAt = FirstDifference(live, data.after, dataSize, kScratchBegin - kDataBegin, kScratchEnd - kDataBegin);
    const uint32_t surfaceAt = FirstDifference(low, surface.after, surfaceSize, 0, 0);
    const uint32_t recordAt = FirstDifference(record, recordAfter, recordSize, 0, 0);
    if (dataAt != dataSize || surfaceAt != surfaceSize || recordAt != recordSize || listDiffers ||
        result != expectedResult) {
        if (s.mismatches++ < 8) {
            const uint32_t pitch = *(uint32_t *)kSurfacePitch;
            S4R_Log("drawdiff MISMATCH slot %d args %08X %08X %08X %08X %08X %08X result %u/%u", slot, a1,
                    (uint32_t)x, (uint32_t)y, info, a5, a6, result, expectedResult);
            if (dataAt != dataSize)
                S4R_Log("drawdiff   data %08X is %02X, original %02X", kDataBegin + dataAt, live[dataAt], data.after[dataAt]);
            if (surfaceAt != surfaceSize)
                S4R_Log("drawdiff   surface row %u byte %u is %02X, original %02X (before %02X)", pitch ? surfaceAt / pitch : 0,
                        pitch ? surfaceAt % pitch : surfaceAt, low[surfaceAt], surface.after[surfaceAt],
                        surface.before[surfaceAt]);
            if (recordAt != recordSize)
                S4R_Log("drawdiff   record +%X is %02X, original %02X", recordAt, record[recordAt], recordAfter[recordAt]);
            if (listDiffers)
                S4R_Log("drawdiff   list differs at +%X, count %u, original %u", listAt, *count, countAfter);
        }
        /* keep the picture and the engine state of the original */
        memcpy(live, data.after, dataSize);
        memcpy(low, surface.after, surfaceSize);
        memcpy(record, recordAfter, recordSize);
        if (listSize != 0) {
            memcpy(list, listAfter, listSize);
            *count = countAfter;
        }
        return expectedResult;
    }
    return result;
}

template <int Slot> uint8_t CC_CDECL Hook(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6)
{
    const uint32_t interval = Interval();
    const ObjectDrawProc port = sProcs[Slot].port;
    if (interval == 0)
        return port ? port(a1, x, y, info, a5, a6) : Original(Slot)(a1, x, y, info, a5, a6);

    SlotStats &s = sStats[Slot];
    const uint32_t call = s.calls++;
    static uint32_t lastReport;
    const uint32_t now = GetTickCount();
    if (now - lastReport > 1000) {
        lastReport = now;
        for (int i = 0; i < DrawShadow::kProcCount; i++)
            S4R_Log("drawdiff slot %d %s: calls %u compared %u drew %u mismatches %u", i, sProcs[i].port ? "port" : "orig",
                    sStats[i].calls, sStats[i].compared, sStats[i].changed, sStats[i].mismatches);
    }
    if (call % interval != 0 || !Compared(Slot))
        return port ? port(a1, x, y, info, a5, a6) : Original(Slot)(a1, x, y, info, a5, a6);
    if (port == NULL) {
        sProcs[Slot].port = Original(Slot);
        const uint8_t result = Compare(Slot, a1, x, y, info, a5, a6);
        sProcs[Slot].port = NULL;
        return result;
    }
    return Compare(Slot, a1, x, y, info, a5, a6);
}

} /* namespace */

template <int Slot> uint8_t CC_CDECL DrawShadow::Run(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6)
{
    return Hook<Slot>(a1, x, y, info, a5, a6);
}

template uint8_t CC_CDECL DrawShadow::Run<0>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL DrawShadow::Run<1>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL DrawShadow::Run<2>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL DrawShadow::Run<3>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL DrawShadow::Run<4>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL DrawShadow::Run<5>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL DrawShadow::Run<6>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);

} /* namespace engine::gfxengine::objectdraw */
