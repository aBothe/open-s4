#include "MovedGlobals.hpp"

#include <stddef.h>
#include <stdint.h>

#include "ExeImage.hpp"
#include "../s4.h"

namespace engine {

static const struct {
    const void *place;
    size_t      size;
    const char *name;
} kMoved[] = {
    {reinterpret_cast<const void *>(EXE_ADDRESS(0x00805E28)), 4, "CAIResourceMap::StepCount"},
    {reinterpret_cast<const void *>(EXE_ADDRESS(0x00805E2C)), 4, "CAIResourceMap::CachedThreshold"},
    {reinterpret_cast<const void *>(EXE_ADDRESS(0x00869D40)), 4, "SpareWordPoolDword"},
    {reinterpret_cast<const void *>(EXE_ADDRESS(0x009F8CAC)), 4, "WalkTables::CellResetPending"},
};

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

} // namespace engine
