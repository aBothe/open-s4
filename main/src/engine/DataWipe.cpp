#include <windows.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "engine/DataWipe.hpp"
#include "engine/NoExeMode.hpp"
#include "s4.h"

namespace engine {
namespace {

/* data that stays in the exe for a reason: accesses inside are not reported (addresses of 2.50.1516: tools/dataallow.py; other
 * builds have no list yet, so everything is reported there) */
struct AllowedData {
    uintptr_t   first;
    uintptr_t   end;
    const char *reason;
};
constexpr AllowedData kAllowed[] = {
#include "engine/versions/DataAllow1516.inc"
    {0, 0, ""},
};

uintptr_t gFirst, gEnd;
DWORD     gPeriod;

/* the accesses already logged: (address, instruction) pairs in an open-addressed table */
constexpr unsigned kSeenSize = 1u << 18;
uint64_t           gSeen[kSeenSize];

bool FirstTime(uintptr_t address, uintptr_t instruction)
{
    const uint64_t key = (static_cast<uint64_t>(address & ~3u) << 32) | instruction;
    unsigned at = static_cast<unsigned>((key * 0x9E3779B97F4A7C15ull) >> 46);
    for (unsigned tries = 0; tries < 64; tries++, at = (at + 1) % kSeenSize) {
        const uint64_t old = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64 *>(&gSeen[at]), key, 0);
        if (old == 0)
            return true;
        if (old == key)
            return false;
    }
    return false;
}

LONG CALLBACK OnAccess(EXCEPTION_POINTERS *info)
{
    const EXCEPTION_RECORD *record = info->ExceptionRecord;
    if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || record->NumberParameters < 2)
        return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t address = record->ExceptionInformation[1];
    if (address < gFirst || address >= gEnd)
        return EXCEPTION_CONTINUE_SEARCH;
    DWORD old;
    VirtualProtect(reinterpret_cast<void *>(address & ~0xFFFu), 0x1000, PAGE_READWRITE, &old);
    for (const AllowedData &allowed : kAllowed)
        if (address >= allowed.first && address < allowed.end)
            return EXCEPTION_CONTINUE_EXECUTION;
    const uintptr_t instruction = reinterpret_cast<uintptr_t>(record->ExceptionAddress);
    if (FirstTime(address, instruction)) {
        HMODULE module = NULL;
        char    path[MAX_PATH] = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCSTR>(instruction), &module))
            GetModuleFileNameA(module, path, MAX_PATH);
        const char *name = strrchr(path, '\\');
        S4R_Log("DATA %c %08X from %s+%X", record->ExceptionInformation[0] ? 'W' : 'R', static_cast<unsigned>(address),
                name ? name + 1 : path, static_cast<unsigned>(instruction - reinterpret_cast<uintptr_t>(module)));
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

DWORD WINAPI Rearm(void *)
{
    for (;;) {
        Sleep(gPeriod);
        DWORD old;
        VirtualProtect(reinterpret_cast<void *>(gFirst), gEnd - gFirst, PAGE_NOACCESS, &old);
    }
}

} // namespace

void DataWipe::StartIfRequested()
{
    /* S4REBUILD_NOEXE keeps the exe's data closed; this test would open it again */
    if (NoExeMode::Active())
        return;
    char value[8] = "";
    if (GetEnvironmentVariableA("S4REBUILD_DATAWIPE", value, sizeof value) == 0 || value[0] == '0')
        return;
    gPeriod = static_cast<DWORD>(atoi(value));
    if (gPeriod < 5)
        gPeriod = 50;

    const uint8_t *base = reinterpret_cast<const uint8_t *>(GetModuleHandleA(NULL));
    const IMAGE_NT_HEADERS *headers = reinterpret_cast<const IMAGE_NT_HEADERS *>(
        base + reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew);
    const IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(headers);
    for (unsigned n = 0; n < headers->FileHeader.NumberOfSections; n++, section++) {
        if (memcmp(section->Name, ".data", 6) != 0)
            continue;
        gFirst = reinterpret_cast<uintptr_t>(base) + section->VirtualAddress;
        gEnd = gFirst + ((section->Misc.VirtualSize + 0xFFF) & ~0xFFFu);
    }
    if (gFirst == 0) {
        S4R_Log("data wipe: the exe has no .data section");
        return;
    }
    AddVectoredExceptionHandler(1, OnAccess);
    CreateThread(NULL, 0, Rearm, NULL, 0, NULL);
    S4R_Log("data wipe: %08X-%08X every %lu ms", static_cast<unsigned>(gFirst), static_cast<unsigned>(gEnd), gPeriod);
}

} // namespace engine
