#include <windows.h>

#include <stdlib.h>
#include <string.h>

#include "engine/ExeImage.hpp"
#include "engine/ExeWipe.hpp"
#include "s4.h"

namespace {

#include "engine/versions/Starts1516.inc"
#include "engine/versions/Starts1508.inc"

struct DllFunctions {
    const char     *name;
    const uint32_t *starts;
    size_t          count;
    uint32_t        textEnd;
};
#include "engine/versions/StartsDll.inc"

struct AllowedFunction {
    uint32_t    start;
    const char *reason;
};
constexpr AllowedFunction kAllowed[] = {
#include "engine/versions/Allow1516.inc"
    {0, ""},
};
/* the exe functions of 2.50.1508; the entries of the engine DLLs are those of the list above */
constexpr AllowedFunction kAllowed1508[] = {
#include "engine/versions/Allow1508.inc"
    {0, ""},
};
constexpr uintptr_t kFirstDllAddress = 0x01000000;

/* one wiped module; original is its code as it was with the hooks installed, for learn mode */
struct Region {
    const uint32_t *starts;
    size_t          count;
    uint32_t        textEnd;
    uint8_t        *original;
};
Region gRegions[1 + sizeof kDllFunctions / sizeof kDllFunctions[0]];
size_t gRegionCount;

bool LearnMode()
{
    char flag[8] = "";
    return GetEnvironmentVariableA("S4REBUILD_WIPE", flag, sizeof flag) && _stricmp(flag, "learn") == 0;
}

/* the index of the function address lies in; count if it is before the first */
size_t FunctionAt(const uint32_t *starts, size_t count, uintptr_t address)
{
    size_t low = 0, high = count;
    while (low < high) {
        const size_t middle = (low + high) / 2;
        if (starts[middle] <= address)
            low = middle + 1;
        else
            high = middle;
    }
    return low ? low - 1 : count;
}

bool IsAllowed(uintptr_t start)
{
    if (start < kFirstDllAddress && engine::RunningExeBuild() == engine::ExeBuild::Mapped) {
        for (const AllowedFunction &entry : kAllowed1508)
            if (entry.start == start)
                return true;
        return false;
    }
    for (const AllowedFunction &entry : kAllowed)
        if (entry.start == start)
            return true;
    return false;
}

const Region *RegionOf(uintptr_t address)
{
    for (size_t i = 0; i < gRegionCount; i++)
        if (address >= gRegions[i].starts[0] && address < gRegions[i].textEnd)
            return &gRegions[i];
    return nullptr;
}

LONG CALLBACK RestoreOnHit(EXCEPTION_POINTERS *pointers)
{
    const uintptr_t at = reinterpret_cast<uintptr_t>(pointers->ExceptionRecord->ExceptionAddress);
    if (pointers->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT)
        return EXCEPTION_CONTINUE_SEARCH;
    const Region *region = RegionOf(at);
    if (!region || !region->original || region->original[at - region->starts[0]] == 0xCC)
        return EXCEPTION_CONTINUE_SEARCH;
    /* another thread may have restored the function between the fault and here */
    if (*reinterpret_cast<const uint8_t *>(at) == 0xCC) {
        const size_t    index = FunctionAt(region->starts, region->count, at);
        const uintptr_t from = region->starts[index];
        const uintptr_t end = index + 1 < region->count ? region->starts[index + 1] : region->textEnd;
        DWORD           protection;
        S4R_Log("WIPE reached %08X in %08X", static_cast<unsigned>(at), static_cast<unsigned>(from));
        VirtualProtect(reinterpret_cast<void *>(from), end - from, PAGE_EXECUTE_READWRITE, &protection);
        memcpy(reinterpret_cast<void *>(from), region->original + (from - region->starts[0]), end - from);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(from), end - from);
    }
    pointers->ContextRecord->Eip = static_cast<DWORD>(at);
    return EXCEPTION_CONTINUE_EXECUTION;
}

unsigned WipeRegion(const uint32_t *starts, size_t count, uint32_t textEnd, const uintptr_t *hooked, size_t hookedCount)
{
    void        *text = reinterpret_cast<void *>(static_cast<uintptr_t>(starts[0]));
    const size_t size = textEnd - starts[0];
    DWORD        protection;
    uint8_t     *isHooked = static_cast<uint8_t *>(calloc(count, 1));
    if (!isHooked || !VirtualProtect(text, size, PAGE_EXECUTE_READWRITE, &protection))
        return 0;
    Region &region = gRegions[gRegionCount];
    region = {starts, count, textEnd, nullptr};
    if (LearnMode()) {
        region.original = static_cast<uint8_t *>(malloc(size));
        if (!region.original)
            return 0;
        memcpy(region.original, text, size);
        static bool handled;
        if (!handled)
            AddVectoredExceptionHandler(1, RestoreOnHit);
        handled = true;
    }
    gRegionCount++;
    /* which functions start with a jump of ours */
    size_t unlisted = 0;
    for (size_t i = 0; i < hookedCount; i++) {
        const size_t index = FunctionAt(starts, count, hooked[i]);
        if (index != count && starts[index] == hooked[i])
            isHooked[index] = 1;
        else
            unlisted++; /* the fill of the function before would overwrite its jump */
    }
    if (unlisted)
        S4R_Log("wipe test: %u hooks have no start in the table", static_cast<unsigned>(unlisted));
    unsigned filled = 0;
    for (size_t i = 0; i < count; i++) {
        if (!isHooked[i] && IsAllowed(starts[i]))
            continue;
        const uintptr_t from = starts[i] + (isHooked[i] ? 5 : 0), end = i + 1 < count ? starts[i + 1] : textEnd;
        if (end <= from)
            continue;
        memset(reinterpret_cast<void *>(from), 0xCC, end - from);
        filled += static_cast<unsigned>(end - from);
    }
    FlushInstructionCache(GetCurrentProcess(), text, size);
    free(isHooked);
    return filled;
}

} // namespace

bool engine::ExeWipe::Requested()
{
    char flag[8] = "";
    return GetEnvironmentVariableA("S4REBUILD_WIPE", flag, sizeof flag) && flag[0] != '0';
}

unsigned engine::ExeWipe::WipeExe(const uintptr_t *hooked, size_t count)
{
    if (engine::RunningExeBuild() == engine::ExeBuild::Mapped)
        return WipeRegion(kFunctionStarts1508, sizeof kFunctionStarts1508 / sizeof kFunctionStarts1508[0], kTextEnd1508,
                          hooked, count);
    return WipeRegion(kFunctionStarts1516, sizeof kFunctionStarts1516 / sizeof kFunctionStarts1516[0], kTextEnd1516,
                      hooked, count);
}

void engine::ExeWipe::WipeDll(const char *dllName, const uintptr_t *hooked, size_t count)
{
    for (const DllFunctions &dll : kDllFunctions)
        if (_stricmp(dll.name, dllName) == 0)
            S4R_Log("wipe test: %u bytes of %s filled with int3",
                    WipeRegion(dll.starts, dll.count, dll.textEnd, hooked, count), dllName);
}

bool engine::ExeWipe::Contains(uintptr_t address) { return RegionOf(address) != nullptr; }
