/*
 * S4EditorRebuild.dll: replaces functions of S4Editor.exe (timestamp 0x3C058D14, or the one in HookTable.inc) with rebuilt
 * ones by a jump at their entry. The table is generated from editor\hooks\*.txt by editor\tools\gen_hooks.py. A hook whose
 * first bytes do not match is not installed. S4REBUILD_EDITOR_HOOKS=0 installs none (the original editor, for comparison).
 * The log is S4EditorRebuild.log next to the DLL.
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "EditorHeap.hpp"
#include "data/MovedGlobalsLog.hpp"
#include "HookIncludes.inc"

namespace {

HMODULE g_module;

struct EditorHook {
    uintptr_t address;   /* entry in S4Editor.exe */
    uint8_t expected[5]; /* its first bytes */
    void *replacement;
    const char *name;
};

const EditorHook kHooks[] = {
#include "HookTable.inc"
};

bool Install(const EditorHook &hook)
{
    uint8_t *const at = reinterpret_cast<uint8_t *>(hook.address);
    if (memcmp(at, hook.expected, sizeof hook.expected) != 0)
        return false;
    DWORD old = 0;
    if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old))
        return false;
    const int32_t relative = static_cast<int32_t>(reinterpret_cast<uintptr_t>(hook.replacement) - (hook.address + 5));
    at[0] = 0xE9;
    memcpy(at + 1, &relative, sizeof relative);
    VirtualProtect(at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 5);
    return true;
}

} // namespace

void S4R_Log(const char *format, ...)
{
    char path[MAX_PATH];
    DWORD length = GetModuleFileNameA(g_module, path, MAX_PATH - 4);
    if (length < 4)
        return;
    strcpy(path + length - 3, "log");
    if (FILE *file = fopen(path, "a")) {
        va_list arguments;
        va_start(arguments, format);
        vfprintf(file, format, arguments);
        va_end(arguments);
        fputc('\n', file);
        fclose(file);
    }
}

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, void *)
{
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    g_module = instance;
    DisableThreadLibraryCalls(instance);
    char off[4] = "";
    if (GetEnvironmentVariableA("S4REBUILD_EDITOR_HOOKS", off, sizeof off) == 1 && off[0] == '0') {
        S4R_Log("hooks off");
        return TRUE;
    }
    if (!S4E_UseEditorHeap(instance)) {
        S4R_Log("FAILED to use the editor's heap: no hooks");
        return TRUE;
    }
    unsigned installed = 0;
    for (const EditorHook &hook : kHooks) {
        if (Install(hook))
            installed++;
        else
            S4R_Log("FAILED to hook %s", hook.name);
    }
    S4R_Log("%u of %u hooks installed", installed, static_cast<unsigned>(sizeof kHooks / sizeof kHooks[0]));
    /* the moved globals are logged by MovedData::Switch, when their addresses are the copy's */
    return TRUE;
}
