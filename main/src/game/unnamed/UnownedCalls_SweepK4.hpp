/* game/unnamed/UnownedCalls_SweepK4.hpp - free functions of S4_Main.exe that no class owns (the sweep of list 4). The thunks are in the
 * global namespace; the names describe what the listing does, because the meaning of the globals is not known.
 *   0x4B0F50: stdcall, three arguments: calls 0x441D30 (thiscall, no argument) on the object at +0x58 of the first argument.
 *   0x4B1150: stdcall, one argument: finds the entry of the object's kind (table pointer at 0x794F24, index = byte +0x20 >> 4)
 *             with 0x4B1BF0 and returns whether the dword at +4 of that entry is 0x20.
 *   0x4B72D0: cdecl, two arguments: returns 0x4B6D30 (cdecl, two arguments) on the dword of table entry 0x7D19B4 + 48 * index and the second argument.
 *   0x4B73A0: cdecl, three arguments: picks the table value of entry 0x7D19B4 + 48 * index (5 when index - 1 is not below the count at
 *             0x7D207C), then calls 0x4B73E0 (cdecl) with it and the two out-pointers; returns the second out-pointer (eax of 0x4B73E0).
 *   0x4B7A30: cdecl, two arguments: pointer table 0x738A4C[index]; returns the object when its byte +0xA is 1, bit 0x2000000 of the dword
 *             at +0x14 is set and its word at +0xC equals the second argument; otherwise 0.
 *   0x4BC9F0: cdecl, no arguments: new(4) (operator new 0x5B0242) with the vptr 0x5D816C; returns 0 when the allocation fails.
 *   0x4C52E0: thiscall, no arguments: the listing reads the high byte of its own ecx after 'push ecx' (the byte at [esp+3]) and stores it
 *             at +0, then zeroes the dwords at +4, +8 and +0xC. The rebuilt function does the same with the high byte of this.
 *   0x4E1E60: cdecl, no arguments: IGfxEngine::DestroyGuiSurface (import, stdcall) on the engine at 0xA32A08 with the int at 0x653E60;
 *             the bool is the import's return value. */
#ifndef S4R_GAME_UNNAMED_UNOWNEDCALLS_SWEEPK4_HPP
#define S4R_GAME_UNNAMED_UNOWNEDCALLS_SWEEPK4_HPP

#include "msvc6.h"

/* 0x4B0F50 (stdcall, three stack arguments; ret 0xC; no result) */
void CC_STDCALL S4R_UnownedCalls_CleanupFieldObject58(void *object, uint32_t unusedSecond, uint32_t unusedThird);
/* 0x4B1150 (stdcall, one stack argument; ret 4; returns al) */
bool CC_STDCALL S4R_UnownedCalls_KindEntryIsTwentyAt4(void *object);
/* 0x4B72D0 (cdecl, two stack arguments; returns eax of 0x4B6D30) */
uint32_t CC_CDECL S4R_UnownedCalls_ClampedTableValue(uint32_t index, uint32_t second);
/* 0x4B73A0 (cdecl, three stack arguments; returns the third one, the eax of 0x4B73E0) */
uint32_t *CC_CDECL S4R_UnownedCalls_TableValuePair(uint32_t index, uint32_t *firstOut, uint32_t *secondOut);
/* 0x4B7A30 (cdecl, two stack arguments; returns eax) */
void *CC_CDECL S4R_UnownedCalls_FindIndexedObjectWithWord(uint32_t index, uint32_t word);
/* 0x4BC9F0 (cdecl, no arguments; returns eax) */
void *CC_CDECL S4R_UnownedCalls_NewVptr5D816C(void);
/* 0x4C52E0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_UnownedCalls_ResetRecordByThisHighByte(void *record);
/* 0x4E1E60 (cdecl, no arguments; ret 0; returns al, the bool of the import) */
bool CC_CDECL S4R_UnownedCalls_DestroyEngineGuiSurface(void);

#endif
