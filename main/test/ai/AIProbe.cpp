/**
 * @file AIProbe.cpp
 * @brief test-only call counter for original functions that are not rebuilt (0x5171B0 and 0x517000)
 * @details
 *   run only in the test build (`build.cmd test`) when `S4REBUILD_SELFTEST=probe` is set; logs "probe: ..." lines to Exe\S4Rebuild.log
 */
#ifdef S4R_TESTS

#include "msvc6.h"
#include "util/Log.hpp"
#include "ai/AIProbe.hpp"

namespace game::ai {

namespace {

struct ProbeSpec {
    const char   *name;
    uintptr_t     addr;
    uint8_t       copy[8];   /* the original instructions the stub runs: the first len bytes of the function */
    uint32_t      len;
    uint32_t      calls;
};

ProbeSpec g_probes[] = {
    {"0x5171B0", 0x005171B0u, {0x53, 0x8B, 0x5C, 0x24, 0x0C, 0, 0, 0}, 5, 0},
    {"0x517000", 0x00517000u, {0x83, 0xEC, 0x20, 0x8B, 0x44, 0x24, 0x40, 0}, 7, 0},
};

/* called from the stub with the probe index: counts the call and logs the first one and every 100th */
void CC_CDECL ProbeHit(uint32_t idx)
{
    ProbeSpec &p = g_probes[idx];
    ++p.calls;
    if (p.calls == 1 || p.calls % 100 == 0)
        S4R_Log("probe: %s called %u times", p.name, (unsigned)p.calls);
}

/* the stub: pushfd, pushad, push idx, call ProbeHit, add esp 4, popad, popfd, the copied instructions, jmp addr+len */
uint8_t *MakeStub(size_t idx)
{
    ProbeSpec &p = g_probes[idx];
    uint8_t *at = static_cast<uint8_t *>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!at)
        return nullptr;
    uint8_t *q = at;
    *q++ = 0x9C;                             /* pushfd */
    *q++ = 0x60;                             /* pushad */
    *q++ = 0x68;                             /* push imm32 idx */
    const uint32_t i32 = static_cast<uint32_t>(idx);
    memcpy(q, &i32, 4);
    q += 4;
    *q++ = 0xE8;                             /* call ProbeHit */
    const int32_t relCall = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&ProbeHit) - (reinterpret_cast<uintptr_t>(q) + 4));
    memcpy(q, &relCall, 4);
    q += 4;
    *q++ = 0x83;                             /* add esp, 4 */
    *q++ = 0xC4;
    *q++ = 0x04;
    *q++ = 0x61;                             /* popad */
    *q++ = 0x9D;                             /* popfd */
    memcpy(q, p.copy, p.len);
    q += p.len;
    *q++ = 0xE9;                             /* jmp addr + len */
    const int32_t relJmp = static_cast<int32_t>((p.addr + p.len) - (reinterpret_cast<uintptr_t>(q) + 4));
    memcpy(q, &relJmp, 4);
    return at;
}

void Patch(uintptr_t addr, const uint8_t *stub)
{
    DWORD old = 0;
    VirtualProtect(reinterpret_cast<LPVOID>(addr), 5, PAGE_EXECUTE_READWRITE, &old);
    *reinterpret_cast<uint8_t *>(addr) = 0xE9;
    const int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (addr + 5));
    memcpy(reinterpret_cast<void *>(addr + 1), &rel, 4);
    VirtualProtect(reinterpret_cast<LPVOID>(addr), 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<LPCVOID>(addr), 5);
}

} /* namespace */

void AIProbeRunOnce()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    char flag[16];
    if (!(GetEnvironmentVariableA("S4REBUILD_SELFTEST", flag, sizeof flag) && lstrcmpA(flag, "probe") == 0))
        return;
    for (size_t i = 0; i < sizeof g_probes / sizeof g_probes[0]; ++i) {
        uint8_t *stub = MakeStub(i);
        if (!stub) {
            S4R_Log("probe: no memory for %s", g_probes[i].name);
            continue;
        }
        Patch(g_probes[i].addr, stub);
        S4R_Log("probe: installed on %s (%u bytes copied)", g_probes[i].name, (unsigned)g_probes[i].len);
    }
}

} /* namespace game::ai */

#endif
