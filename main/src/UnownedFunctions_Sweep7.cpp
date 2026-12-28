/* UnownedFunctions_Sweep7.cpp - the free functions of UnownedFunctions_Sweep7.hpp (no class owns them). Namespace: none (global). */
#include "engine/ExeImage.hpp"
#include "UnownedFunctions_Sweep7.hpp"
#include "BBSupportImports.h"

/* 0x508FE0 (cdecl, no arguments; ret 0): push 0xBE; BB_Support!BBSupportEnableTraceLevel (stdcall); ret. */
void CC_CDECL S4R_EnableTraceLevel0xBE_Sweep7(void)
{
    BBSupportEnableTraceLevel(0xBE);
}

/* 0x509010 (cdecl, no arguments; ret 0): push 0xBE; BB_Support!BBSupportDisableTraceLevel (stdcall); ret. */
void CC_CDECL S4R_DisableTraceLevel0xBE_Sweep7(void)
{
    BBSupportDisableTraceLevel(0xBE);
}

/* 0x4FAED0 (cdecl, no arguments; ret 0; returns eax = the new value): the dword at 0x7D2804 is incremented and stored back.
 * The global has no name yet. */
uint32_t CC_CDECL S4R_NextCounter_Sweep7(void)
{
    uint32_t &counter = *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x007D2804u)));
    ++counter;
    return counter;
}

/* 0x4FDB70 (thiscall, one stack argument: the index; ret 4; returns eax): mov eax, [esp+4]; mov eax, [ecx + eax*4 + 0x10].
 * The index is not checked, as in the original. */
uint32_t CC_THISCALL S4R_IndexedDwordAt10_Sweep7(void *self, uint32_t index)
{
    uint32_t *array = reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x10);
    return array[index];
}
