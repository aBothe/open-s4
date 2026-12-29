#include "MovedGlobals.hpp"

#include <stddef.h>
#include <stdint.h>

#include "../s4.h"

namespace engine {

static const struct {
    const void *place;
    size_t      size;
    const char *name;
} kMoved[] = {
    {reinterpret_cast<const void *>(0x00805E28u), 4, "CAIResourceMap::StepCount"},
    {reinterpret_cast<const void *>(0x00805E2Cu), 4, "CAIResourceMap::CachedThreshold"},
    {reinterpret_cast<const void *>(0x00869D40u), 4, "SpareWordPoolDword"},
    {reinterpret_cast<const void *>(0x009F8CACu), 4, "WalkTables::CellResetPending"},
};

/* whole structures: too large for a watchpoint, so their old places are filled and compared. A stray read gets the fill
   byte, which shows as a crash or another seed trace, though not for certain. */
/* volatile: the places stay data words, which tools/independence.py leaves out; folded into code they would count */
static const struct {
    volatile uintptr_t place;
    size_t      size;
    const char *name;
} kMovedRanges[] = {
    {0x00738A4Cu, 0x40000u, "CObjectList"},
    {0x00795938u, 0x9A70u, "CStatistic"},
    {0x006E4F80u, 0x472F4u, "CBuildingLists"},
    {0x0072C450u, 0x1C44u, "CSettlers"},
    {0x00779890u, 0x100CCu, "CEcoSectorManager"},
    {0x00789C40u, 0x9B8Cu, "CEndStatistic"},
    {0x0068CDB8u, 0x188u, "CAnimalManager"},
    {0x007B8ED0u, 0x4C4u, "CGameSettings"},
    {0x00A18278u, 0x18A10u, "CMenuItemList"},
    {0x00A09D30u, 0x7F0u, "CTextScroller of the add-on screens"},
    {0x00A0A548u, 0x7F0u, "CTextScroller"},
    {0x0079F3C8u, 0x14BC8u, "CStatisticArchive"},
    {0x00794B98u, 0x6Cu, "CInputProcessor"},
    {0x00794C08u, 0x10u, "CInputProcessor selected ids"},
};
static constexpr unsigned kRangeCount = sizeof(kMovedRanges) / sizeof(kMovedRanges[0]);
static constexpr uint8_t  kFill       = 0xCD;
static bool g_filled;
static bool g_rangeWritten[kRangeCount];

static const unsigned kCount = sizeof(kMoved) / sizeof(kMoved[0]);
static_assert(kCount <= 4, "the processor has four watchpoints");
static bool g_written[kCount];

static LONG CALLBACK OnWatchpoint(EXCEPTION_POINTERS *info)
{
    const DWORD hit = info->ContextRecord->Dr6 & 0xF;
    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP || hit == 0)
        return EXCEPTION_CONTINUE_SEARCH;
    for (unsigned n = 0; n < kCount; n++) {
        if ((hit & (1u << n)) != 0 && !g_written[n]) {
            g_written[n] = true;
            S4R_Log("moved global accessed at its old place: %s, by the instruction before %08X", kMoved[n].name,
                    static_cast<unsigned>(info->ContextRecord->Eip));
        }
    }
    info->ContextRecord->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}

void MovedGlobals::Watch()
{
    char value[4];
    if (GetEnvironmentVariableA("S4REBUILD_WATCHMOVED", value, sizeof value) == 0)
        return;

    for (const auto &range : kMovedRanges)
        __builtin_memset(reinterpret_cast<void *>(static_cast<uintptr_t>(range.place)), kFill, range.size);
    g_filled = true;
    S4R_Log("moved globals: filled %u old structures", kRangeCount);

    AddVectoredExceptionHandler(1, OnWatchpoint);
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    DWORD *const address[4] = {&context.Dr0, &context.Dr1, &context.Dr2, &context.Dr3};
    for (unsigned n = 0; n < kCount; n++) {
        *address[n] = static_cast<DWORD>(reinterpret_cast<uintptr_t>(kMoved[n].place));
        context.Dr7 |= 1u << (2 * n);                       /* enabled for this thread */
        context.Dr7 |= 3u << (16 + 4 * n);                  /* on reads and writes */
        context.Dr7 |= (kMoved[n].size == 4 ? 3u : 0u) << (18 + 4 * n); /* four bytes, else one */
    }
    const BOOL set = SetThreadContext(GetCurrentThread(), &context);
    S4R_Log("moved globals: %s %u old places", set ? "watching" : "could not watch", kCount);
}

void MovedGlobals::Check()
{
    if (!g_filled)
        return;
    for (unsigned n = 0; n < kRangeCount; n++) {
        const uint8_t *const place = reinterpret_cast<const uint8_t *>(kMovedRanges[n].place);
        for (size_t offset = 0; offset < kMovedRanges[n].size && !g_rangeWritten[n]; offset++) {
            if (place[offset] != kFill) {
                g_rangeWritten[n] = true;
                S4R_Log("moved structure written at its old place: %s, offset 0x%X", kMovedRanges[n].name,
                        static_cast<unsigned>(offset));
            }
        }
    }
}

} // namespace engine
