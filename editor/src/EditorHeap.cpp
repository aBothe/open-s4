/* The DLL's heap is the editor's: its imports of malloc and its family are pointed at MSVCRT.dll, which S4Editor.exe
 * allocates with, so a block may be allocated by original code and freed by rebuilt code and the other way round.
 * The import table is patched, not the names defined, because the compiler and libc++ call through the import slots. */
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "EditorHeap.hpp"

bool S4E_UseEditorHeap(HMODULE module)
{
    uint8_t *const base = reinterpret_cast<uint8_t *>(module);
    const auto *const headers =
        reinterpret_cast<const IMAGE_NT_HEADERS *>(base + reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew);
    const HMODULE msvcrt = GetModuleHandleA("msvcrt.dll");
    if (!msvcrt)
        return false;
    const auto &directory = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto *library = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR *>(base + directory.VirtualAddress); library->Name; library++) {
        const auto *name = reinterpret_cast<const IMAGE_THUNK_DATA *>(base + library->OriginalFirstThunk);
        auto *slot       = reinterpret_cast<IMAGE_THUNK_DATA *>(base + library->FirstThunk);
        for (; name->u1.AddressOfData; name++, slot++) {
            if (IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal))
                continue;
            const char *const symbol =
                reinterpret_cast<const char *>(reinterpret_cast<const IMAGE_IMPORT_BY_NAME *>(base + name->u1.AddressOfData)->Name);
            if (strcmp(symbol, "malloc") != 0 && strcmp(symbol, "free") != 0 && strcmp(symbol, "calloc") != 0
                && strcmp(symbol, "realloc") != 0)
                continue;
            const FARPROC original = GetProcAddress(msvcrt, symbol);
            DWORD old = 0;
            if (!original || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old))
                return false;
            slot->u1.Function = reinterpret_cast<uintptr_t>(original);
            VirtualProtect(slot, sizeof *slot, old, &old);
        }
    }
    return true;
}
