#include <windows.h>

#include <stdlib.h>
#include <string.h>

#include "engine/ExeWipe.hpp"
#include "s4.h"

namespace {

#include "engine/versions/Starts1516.inc"

struct AllowedFunction {
    uint32_t    start;
    const char *reason;
};
constexpr AllowedFunction kAllowed[] = {
#include "engine/versions/Allow1516.inc"
    {0, ""},
};

constexpr uintptr_t kTextStart = 0x401000;
constexpr size_t    kStartCount = sizeof kFunctionStarts / sizeof kFunctionStarts[0];

uint8_t *gOriginal; /* .text as it was with the hooks installed, for learn mode */

/* the index of the function address lies in; kStartCount if it is before the first */
size_t FunctionAt(uintptr_t address)
{
    size_t low = 0, high = kStartCount;
    while (low < high) {
        const size_t middle = (low + high) / 2;
        if (kFunctionStarts[middle] <= address)
            low = middle + 1;
        else
            high = middle;
    }
    return low ? low - 1 : kStartCount;
}

uintptr_t FunctionEnd(size_t index) { return index + 1 < kStartCount ? kFunctionStarts[index + 1] : kTextEnd; }

bool IsAllowed(uintptr_t start)
{
    for (const AllowedFunction &entry : kAllowed)
        if (entry.start == start)
            return true;
    return false;
}

LONG CALLBACK RestoreOnHit(EXCEPTION_POINTERS *pointers)
{
    const uintptr_t at = reinterpret_cast<uintptr_t>(pointers->ExceptionRecord->ExceptionAddress);
    if (pointers->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT || at < kTextStart || at >= kTextEnd ||
        *reinterpret_cast<const uint8_t *>(at) != 0xCC || gOriginal[at - kTextStart] == 0xCC) {
        /* another thread may have restored it between the fault and here */
        if (pointers->ExceptionRecord->ExceptionCode == EXCEPTION_BREAKPOINT && at >= kTextStart && at < kTextEnd &&
            gOriginal[at - kTextStart] != 0xCC) {
            pointers->ContextRecord->Eip = static_cast<DWORD>(at);
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const size_t index = FunctionAt(at);
    if (index == kStartCount)
        return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t from = kFunctionStarts[index], end = FunctionEnd(index);
    S4R_Log("WIPE reached %08X in %08X", static_cast<unsigned>(at), static_cast<unsigned>(from));
    memcpy(reinterpret_cast<void *>(from), gOriginal + (from - kTextStart), end - from);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(from), end - from);
    pointers->ContextRecord->Eip = static_cast<DWORD>(at);
    return EXCEPTION_CONTINUE_EXECUTION;
}

} // namespace

unsigned engine::ExeWipe::WipeAll(const uintptr_t *hooked, size_t count, bool learn)
{
    const size_t size = kTextEnd - kTextStart;
    DWORD        protection;
    if (!VirtualProtect(reinterpret_cast<void *>(kTextStart), size, PAGE_EXECUTE_READWRITE, &protection))
        return 0;
    if (learn) {
        gOriginal = static_cast<uint8_t *>(malloc(size));
        if (!gOriginal)
            return 0;
        memcpy(gOriginal, reinterpret_cast<const void *>(kTextStart), size);
        AddVectoredExceptionHandler(1, RestoreOnHit);
    }
    /* which functions start with a jump of ours */
    static uint8_t isHooked[kStartCount];
    for (size_t i = 0; i < count; i++) {
        const size_t index = FunctionAt(hooked[i]);
        if (index != kStartCount && kFunctionStarts[index] == hooked[i])
            isHooked[index] = 1;
    }
    unsigned filled = 0;
    for (size_t i = 0; i < kStartCount; i++) {
        if (!isHooked[i] && IsAllowed(kFunctionStarts[i]))
            continue;
        const uintptr_t from = kFunctionStarts[i] + (isHooked[i] ? 5 : 0), end = FunctionEnd(i);
        if (end <= from)
            continue;
        memset(reinterpret_cast<void *>(from), 0xCC, end - from);
        filled += static_cast<unsigned>(end - from);
    }
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(kTextStart), size);
    return filled;
}
