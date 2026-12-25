/*
 * HardwareShadow.cpp - see HardwareShadow.hpp. The original is kept callable through a trampoline: a copy of its
 * prologue followed by a jump back behind it.
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/objectdraw/HardwareShadow.hpp"
#include "engine/gfxengine/objectdraw/HardwareHelpers.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawProc.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot4.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot6.hpp"

namespace engine::gfxengine::objectdraw {
namespace {

constexpr int kSlots = 7;

struct ProcInfo {
    uint32_t addr;       /* original entry */
    uint32_t prologue;   /* whole instructions covering at least 5 bytes (all position independent) */
    uint8_t head[5];     /* the first bytes, which the hook overwrites */
    ObjectDrawProc port;
};

const ProcInfo sProcs[kSlots] = {
    {0x18C08C50, 5, {0x83, 0xEC, 0x0C, 0x53, 0x55}, ObjectDrawHardwareSlot0::Run},
    {0x18C09F30, 8, {0x83, 0xEC, 0x0C, 0x57, 0x8B}, ObjectDrawHardwareSlot1::Run},
    {0x18C0A3E0, 5, {0x83, 0xEC, 0x38, 0x53, 0x55}, ObjectDrawHardwareSlot2::Run},
    {0x18C09230, 8, {0x83, 0xEC, 0x4C, 0x53, 0x8B}, ObjectDrawHardwareSlot3::Run},
    {0x18C0A2C0, 7, {0x53, 0x8B, 0x1D, 0x40, 0x65}, ObjectDrawHardwareSlot4::Run},
    {0x18C0AB30, 7, {0x53, 0x8B, 0x1D, 0x58, 0x67}, ObjectDrawHardwareSlot5::Run},
    {0x18C09110, 7, {0x83, 0xEC, 0x0C, 0x8B, 0x44}, ObjectDrawHardwareSlot6::Run},
};

/* the data sections of GfxEngine.dll (.data with its zero part) */
constexpr uint32_t kDataBegin = 0x18C38000, kDataEnd = 0x18CB8000;
/* the palette and row scratch blocks that the draws fill before a helper reads them */
constexpr uint32_t kScratchBegin = 0x18C74A40, kScratchEnd = 0x18C74D80;
/* the object record the draws take as their info argument (slot 6 may take an index elsewhere) */
constexpr uint32_t kRecordSize = 0x2D0;
/* slot 3 appends to a list on its caller's stack: a5 is the next free entry (0x18 bytes, at most two), a6 the count */
constexpr int kListSlot = 3;
constexpr uint32_t kListBytes = 2 * 0x18;

/* --- the recorders --- */

constexpr int kMaxArgs = 14, kMaxCalls = 64;
struct Call {
    uint32_t helper;
    uint32_t args[kMaxArgs];
    uint32_t scratch; /* hash of the scratch blocks at the time of the call */
};
struct Log { uint32_t count; Call calls[kMaxCalls]; };
Log *sLog;

uint32_t ScratchHash()
{
    uint32_t h = 2166136261u;
    for (uint32_t a = kScratchBegin; a < kScratchEnd; a++)
        h = (h ^ *(const uint8_t *)(uintptr_t)a) * 16777619u;
    return h;
}

void Record(uint32_t helper, const uint32_t *args, int n)
{
    if (sLog->count < kMaxCalls) {
        Call &c = sLog->calls[sLog->count];
        c.helper = helper;
        for (int i = 0; i < kMaxArgs; i++)
            c.args[i] = i < n ? args[i] : 0;
        c.scratch = ScratchHash();
    }
    sLog->count++;
}

uint8_t CC_CDECL CachedPictureStub(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6,
                                   uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12)
{
    const uint32_t args[] = {a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12};
    Record(HardwareHelpers::kCachedPicture, args, 12);
    return 1;
}

void CC_CDECL BlitStub(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                       uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14)
{
    /* a1 is never read by the helper, a14 is a byte */
    const uint32_t args[] = {0 * a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14 & 0xFF};
    Record(HardwareHelpers::kBlit, args, 14);
}

void CC_CDECL CacheEntryStub(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                             uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11)
{
    /* the last three are bytes */
    const uint32_t args[] = {a1, a2, a3, a4, a5, a6, a7, a8, a9 & 0xFF, a10 & 0xFF, a11 & 0xFF};
    Record(HardwareHelpers::kCacheEntry, args, 11);
}

struct Patch {
    uint32_t addr;
    const void *stub;
    uint8_t saved[5];

    void Install()
    {
        DWORD old;
        VirtualProtect((void *)(uintptr_t)addr, 5, PAGE_EXECUTE_READWRITE, &old);
        memcpy(saved, (const void *)(uintptr_t)addr, 5);
        uint8_t jump[5] = {0xE9};
        const int32_t rel = (int32_t)((uint32_t)(uintptr_t)stub - (addr + 5));
        memcpy(jump + 1, &rel, 4);
        memcpy((void *)(uintptr_t)addr, jump, 5);
        FlushInstructionCache(GetCurrentProcess(), (void *)(uintptr_t)addr, 5);
    }
    void Remove()
    {
        memcpy((void *)(uintptr_t)addr, saved, 5);
        FlushInstructionCache(GetCurrentProcess(), (void *)(uintptr_t)addr, 5);
    }
};

Patch sPatches[] = {
    {HardwareHelpers::kCachedPicture, (const void *)CachedPictureStub, {}},
    {HardwareHelpers::kBlit, (const void *)BlitStub, {}},
    {HardwareHelpers::kCacheEntry, (const void *)CacheEntryStub, {}},
};

/* --- the comparison --- */

ObjectDrawProc Original(int slot)
{
    static ObjectDrawProc tramp[kSlots];
    if (tramp[slot] == NULL) {
        const ProcInfo &p = sProcs[slot];
        uint8_t *code = (uint8_t *)VirtualAlloc(NULL, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        memcpy(code, p.head, 5);
        memcpy(code + 5, (const void *)(uintptr_t)(p.addr + 5), p.prologue - 5);
        code[p.prologue] = 0xE9;
        const int32_t rel = (int32_t)(p.addr + p.prologue - (uint32_t)(uintptr_t)(code + p.prologue + 5));
        memcpy(code + p.prologue + 1, &rel, 4);
        FlushInstructionCache(GetCurrentProcess(), code, 32);
        tramp[slot] = (ObjectDrawProc)code;
    }
    return tramp[slot];
}

uint32_t Setting(const char *name, uint32_t fallback)
{
    char text[16] = {};
    if (GetEnvironmentVariableA(name, text, sizeof text) == 0 || *text < '0' || *text > '9')
        return fallback;
    uint32_t value = 0;
    for (const char *c = text; *c >= '0' && *c <= '9'; c++)
        value = value * 10 + (*c - '0');
    return value;
}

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

struct SlotStats { uint32_t calls, compared, mismatches, helperCalls; };
SlotStats sStats[kSlots];

/* the memory a draw may write */
struct Snapshot {
    uint8_t *data;
    uint8_t record[kRecordSize];
    uint8_t list[kListBytes];
    uint32_t count;
};
struct Targets {
    uint8_t *record;
    uint32_t recordSize;
    uint8_t *list;
    uint32_t *count;
    uint32_t listSize;

    void Save(Snapshot &s) const
    {
        memcpy(s.data, (const void *)(uintptr_t)kDataBegin, kDataEnd - kDataBegin);
        memcpy(s.record, record, recordSize);
        if (listSize != 0) {
            memcpy(s.list, list, listSize);
            s.count = *count;
        }
    }
    void Restore(const Snapshot &s) const
    {
        memcpy((void *)(uintptr_t)kDataBegin, s.data, kDataEnd - kDataBegin);
        memcpy(record, s.record, recordSize);
        if (listSize != 0) {
            memcpy(list, s.list, listSize);
            *count = s.count;
        }
    }
};

void Compare(int slot, uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6)
{
    static Snapshot before, original, port;
    static Log originalLog, portLog;
    const uint32_t dataSize = kDataEnd - kDataBegin;
    if (before.data == NULL) {
        uint8_t *memory = (uint8_t *)VirtualAlloc(NULL, 3 * dataSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (memory == NULL)
            return;
        before.data = memory;
        original.data = memory + dataSize;
        port.data = memory + 2 * dataSize;
    }
    const Targets t = {(uint8_t *)(uintptr_t)info, RecordBytes(info), (uint8_t *)(uintptr_t)a5,
                       (uint32_t *)(uintptr_t)a6, slot == kListSlot ? kListBytes : 0u};
    SlotStats &s = sStats[slot];

    t.Save(before);
    for (Patch &p : sPatches)
        p.Install();
    originalLog.count = portLog.count = 0;
    sLog = &originalLog;
    const uint8_t expected = Original(slot)(a1, x, y, info, a5, a6);
    t.Save(original);
    t.Restore(before);
    sLog = &portLog;
    const uint8_t result = sProcs[slot].port(a1, x, y, info, a5, a6);
    t.Save(port);
    t.Restore(before);
    for (Patch &p : sPatches)
        p.Remove();

    s.compared++;
    s.helperCalls += originalLog.count;
    uint32_t dataAt = 0;
    while (dataAt < dataSize && port.data[dataAt] == original.data[dataAt])
        dataAt++;
    uint32_t recordAt = 0;
    while (recordAt < t.recordSize && port.record[recordAt] == original.record[recordAt])
        recordAt++;
    const bool listDiffers =
        t.listSize != 0 && (memcmp(port.list, original.list, t.listSize) != 0 || port.count != original.count);
    const uint32_t calls = originalLog.count < kMaxCalls ? originalLog.count : kMaxCalls;
    const bool callsDiffer = originalLog.count != portLog.count ||
                             memcmp(originalLog.calls, portLog.calls, calls * sizeof(Call)) != 0;
    if (dataAt == dataSize && recordAt == t.recordSize && !listDiffers && !callsDiffer && result == expected)
        return;
    if (s.mismatches++ >= 8)
        return;
    S4R_Log("hwdrawdiff MISMATCH slot %d args %08X %08X %08X %08X %08X %08X result %u/%u", slot, a1, (uint32_t)x,
            (uint32_t)y, info, a5, a6, result, expected);
    if (dataAt != dataSize)
        S4R_Log("hwdrawdiff   data %08X is %02X, original %02X", kDataBegin + dataAt, port.data[dataAt],
                original.data[dataAt]);
    if (recordAt != t.recordSize)
        S4R_Log("hwdrawdiff   record +%X is %02X, original %02X", recordAt, port.record[recordAt],
                original.record[recordAt]);
    if (listDiffers)
        S4R_Log("hwdrawdiff   list differs, count %u, original %u", port.count, original.count);
    if (originalLog.count != portLog.count)
        S4R_Log("hwdrawdiff   helper calls %u, original %u", portLog.count, originalLog.count);
    for (uint32_t i = 0; i < calls && i < portLog.count; i++) {
        const Call &o = originalLog.calls[i], &p = portLog.calls[i];
        if (o.helper != p.helper) {
            S4R_Log("hwdrawdiff   call %u is %08X, original %08X", i, p.helper, o.helper);
            break;
        }
        for (int k = 0; k < kMaxArgs; k++)
            if (o.args[k] != p.args[k])
                S4R_Log("hwdrawdiff   call %u %08X arg %d is %08X, original %08X", i, o.helper, k + 1, p.args[k],
                        o.args[k]);
        if (o.scratch != p.scratch)
            S4R_Log("hwdrawdiff   call %u %08X: the scratch blocks differ", i, o.helper);
    }
}

template <int Slot> uint8_t Hook(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5, uint32_t a6)
{
    static int32_t interval = -1, only = -1;
    if (interval < 0) {
        only = (int32_t)Setting("S4REBUILD_DRAWDIFF_SLOT", kSlots);
        interval = (int32_t)Setting("S4REBUILD_DRAWDIFF", 0);
    }
    if (interval == 0)
        return sProcs[Slot].port(a1, x, y, info, a5, a6);

    SlotStats &s = sStats[Slot];
    const uint32_t call = s.calls++;
    static uint32_t lastReport;
    const uint32_t now = GetTickCount();
    if (now - lastReport > 1000) {
        lastReport = now;
        for (int i = 0; i < kSlots; i++)
            S4R_Log("hwdrawdiff slot %d: calls %u compared %u helper calls %u mismatches %u", i, sStats[i].calls,
                    sStats[i].compared, sStats[i].helperCalls, sStats[i].mismatches);
    }
    if (call % interval == 0 && (only >= kSlots || only == Slot))
        Compare(Slot, a1, x, y, info, a5, a6);
    /* the picture and the texture cache only ever come from the original while comparing */
    return Original(Slot)(a1, x, y, info, a5, a6);
}

} /* namespace */

template <int Slot> uint8_t CC_CDECL HardwareShadow::Run(uint32_t a1, int32_t x, int32_t y, uint32_t info, uint32_t a5,
                                                         uint32_t a6)
{
    return Hook<Slot>(a1, x, y, info, a5, a6);
}

template uint8_t CC_CDECL HardwareShadow::Run<0>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL HardwareShadow::Run<1>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL HardwareShadow::Run<2>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL HardwareShadow::Run<3>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL HardwareShadow::Run<4>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL HardwareShadow::Run<5>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);
template uint8_t CC_CDECL HardwareShadow::Run<6>(uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t);

} /* namespace engine::gfxengine::objectdraw */
