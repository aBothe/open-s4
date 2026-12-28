/* DllHooks.cpp - installs rebuilt functions into the engine DLLs the game imports */
#include <stdlib.h>
#include <string.h>
#include "s4.h"
#include "engine/DllHooks.hpp"
#include "engine/ExeWipe.hpp"

namespace engine {

namespace {

bool Skipped(const char *tag, const char *skip)
{
    /* whole comma-separated names only */
    size_t len = strlen(tag);
    for (const char *at = strstr(skip, tag); at != NULL; at = strstr(at + 1, tag)) {
        if ((at == skip || at[-1] == ',') && (at[len] == 0 || at[len] == ','))
            return true;
    }
    return false;
}

/* S4REBUILD_COUNT=1: logs the first call of a hook, to show which hooks a test run reaches */
void CC_CDECL LogFirstCall(const char *tag)
{
    S4R_Log("first call: %s", tag);
}

/* a stub that calls LogFirstCall once with all registers and flags kept, then jumps to target */
void *MakeFirstCallStub(unsigned char *at, uint8_t *flag, const char *tag, const void *target)
{
    static const unsigned char code[] = {
        0x80, 0x3D, 0, 0, 0, 0, 0x00,   /* cmp byte [flag], 0 */
        0x75, 0x18,                     /* jne tail */
        0xC6, 0x05, 0, 0, 0, 0, 0x01,   /* mov byte [flag], 1 */
        0x9C, 0x60,                     /* pushfd; pushad */
        0x68, 0, 0, 0, 0,               /* push tag */
        0xE8, 0, 0, 0, 0,               /* call LogFirstCall */
        0x83, 0xC4, 0x04,               /* add esp, 4 */
        0x61, 0x9D,                     /* popad; popfd */
        0xE9, 0, 0, 0, 0};              /* tail: jmp target */
    memcpy(at, code, sizeof code);
    memcpy(at + 2, &flag, 4);
    memcpy(at + 11, &flag, 4);
    memcpy(at + 19, &tag, 4);
    int32_t call = (int32_t)((uintptr_t)&LogFirstCall - (uintptr_t)(at + 28));
    memcpy(at + 24, &call, 4);
    int32_t jump = (int32_t)((uintptr_t)target - (uintptr_t)(at + sizeof code));
    memcpy(at + sizeof code - 4, &jump, 4);
    return at;
}

} /* namespace */

bool InstallDllHooks(const char *dllName, uintptr_t imageBase, const DllHook *hooks, unsigned count)
{
    unsigned char *base = (unsigned char *)GetModuleHandleA(dllName);
    if ((uintptr_t)base != imageBase) {
        S4R_Log("%s hooks: not installed, the DLL is at %p (the rebuild needs 0x%08X)", dllName, base,
                (unsigned)imageBase);
        return false;
    }
    static char skip[32768]; /* as long as the list of the game hooks */
    GetEnvironmentVariableA("S4REBUILD_SKIP", skip, sizeof skip);
    for (unsigned i = 0; i < count; i++) {
        const DllHook &h = hooks[i];
        if (!Skipped(h.tag, skip) && memcmp(base + (h.addr - imageBase), h.expect, 5) != 0) {
            S4R_Log("%s hooks: %s at 0x%08X does not have the expected bytes; no hook installed", dllName, h.tag,
                    (unsigned)h.addr);
            return false;
        }
    }
    char count_[8] = "";
    bool counting = GetEnvironmentVariableA("S4REBUILD_COUNT", count_, sizeof count_) && count_[0] == '1';
    const unsigned kStubSize = 48;
    unsigned char *stubs = NULL;
    if (counting)
        stubs = (unsigned char *)VirtualAlloc(NULL, (kStubSize + 1) * count, MEM_COMMIT | MEM_RESERVE,
                                              PAGE_EXECUTE_READWRITE);
    unsigned installed = 0;
    uintptr_t *hooked = static_cast<uintptr_t *>(malloc(count * sizeof *hooked));
    for (unsigned i = 0; i < count; i++) {
        const DllHook &h = hooks[i];
        if (Skipped(h.tag, skip))
            continue;
        unsigned char *at = base + (h.addr - imageBase);
        DWORD old = 0;
        if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old)) {
            S4R_Log("%s hooks: VirtualProtect failed at 0x%08X; hooks stop here", dllName, (unsigned)h.addr);
            return false;
        }
        const void *target = h.replacement;
        if (stubs)
            target = MakeFirstCallStub(stubs + kStubSize * i, stubs + kStubSize * count + i, h.tag, target);
        int32_t rel = (int32_t)((uintptr_t)target - (uintptr_t)(at + 5));
        at[0] = 0xE9;
        memcpy(at + 1, &rel, 4);
        VirtualProtect(at, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), at, 5);
        if (hooked)
            hooked[installed] = h.addr;
        installed++;
    }
    S4R_Log("%s hooks: %u of %u installed", dllName, installed, count);
    /* GfxEngine has no start table: it wipes itself (GfxEngineHooks.cpp) */
    if (hooked && skip[0] == '\0' && ExeWipe::Requested())
        ExeWipe::WipeDll(dllName, hooked, installed);
    free(hooked);
    return true;
}

unsigned RedirectImports(const char *module, const char *dllName, void *(*replacementOf)(uintptr_t original, const void *context),
                         const void *context, void (*redirected)(uintptr_t original, const void *context), unsigned *total)
{
    *total = 0;
    unsigned char *image = reinterpret_cast<unsigned char *>(GetModuleHandleA(module));
    if (image == nullptr)
        return 0;
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(image + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY &directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    unsigned changed = 0;
    for (auto *descriptor = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR *>(image + directory.VirtualAddress);
         descriptor->Name != 0; descriptor++) {
        if (lstrcmpiA(reinterpret_cast<const char *>(image + descriptor->Name), dllName) != 0)
            continue;
        for (auto *slot = reinterpret_cast<uintptr_t *>(image + descriptor->FirstThunk); *slot != 0; slot++) {
            (*total)++;
            const uintptr_t original = *slot;
            void *replacement = replacementOf(original, context);
            DWORD old = 0;
            if (replacement == nullptr || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old))
                continue;
            *slot = reinterpret_cast<uintptr_t>(replacement);
            VirtualProtect(slot, sizeof *slot, old, &old);
            changed++;
            if (redirected != nullptr)
                redirected(original, context);
        }
    }
    return changed;
}

} /* namespace engine */
