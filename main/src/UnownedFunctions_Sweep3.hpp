/* UnownedFunctions_Sweep3.hpp - rebuilt game functions of S4_Main.exe that no class owns (sweep 3). Each one is a thunk at global
 * scope with its original address; the bodies are in UnownedFunctions_Sweep3.cpp. The owner of an address is given in the comment:
 * a table, a caller or a neighbour. Names are neutral where the owner is unknown. */
#ifndef S4R_UNOWNEDFUNCTIONS_SWEEP3_HPP
#define S4R_UNOWNEDFUNCTIONS_SWEEP3_HPP

#include "msvc6.h"

/* 0x474340 (thiscall, one stack argument: the out dword; ret 4): *out = the dword that the pointer at this+4 points to. Called by
 * GoalTableConstruct.hpp (the first node of a list). Same body as 0x48C9B0, 0x48CE00 and 0x496440. */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_474340(void *self, uint32_t *out);

/* 0x48C9B0 (thiscall, one stack argument; ret 4): the same body as 0x474340. Called by CBuildingSupplyPriority. */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_48C9B0(void *self, uint32_t *out);

/* 0x48CE00 (thiscall, one stack argument; ret 4): the same body as 0x474340. Called by SupplyKindTableEntry. */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_48CE00(void *self, uint32_t *out);

/* 0x496440 (thiscall, one stack argument; ret 4): the same body as 0x474340. Called by the destructor of a list at 0x48FBC0. */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_496440(void *self, uint32_t *out);

/* 0x475060 (stdcall, four stack arguments: base, stride, count and callee; ret 0x10): calls callee (thiscall, no arguments) on
 * base + i * stride for i in 0..count-1. Returns count - 1 when count is not above zero (signed), else the last callee's result. */
typedef int32_t (CC_THISCALL *ElementCalleeFunction)(void *element);
int32_t CC_STDCALL S4R_CallForEachElement_475060(uint8_t *base, uint32_t stride, int32_t count, ElementCalleeFunction callee);

/* 0x47A550 (thiscall, two stack arguments: the out dword and one unused stack argument; ret 8): pops the head node of the list at this:
 * *out = the head, and this becomes the head's first dword. */
uint32_t *CC_THISCALL S4R_PopFrontListNode_47A550(void *self, uint32_t *outNode, uint32_t unusedArgument);

/* 0x487EB0 (thiscall, no arguments; ret 0; returns this in eax): the byte at this becomes 0. */
void *CC_THISCALL S4R_ClearByteAndReturnSelf_487EB0(void *self);

/* 0x48E1D0 (thiscall, no arguments; ret 0; returns the dword at this+4 in eax). */
uint32_t CC_THISCALL S4R_ReadDwordAtOffset4_48E1D0(void *self);

/* 0x48E230 (thiscall, one stack argument; ret 4; returns this in eax): the dword at this becomes the argument. Same body as 0x48EAB0. */
void *CC_THISCALL S4R_StoreArgumentAtSelf_48E230(void *self, uint32_t value);

/* 0x48EAB0 (thiscall, one stack argument; ret 4; returns this in eax): the dword at this becomes the argument. Same body as 0x48E230. */
void *CC_THISCALL S4R_StoreArgumentAtSelf_48EAB0(void *self, uint32_t value);

/* 0x48E650 (cdecl, one stack argument; ret 0; returns it in eax). */
uint32_t CC_CDECL S4R_ReturnFirstArgument_48E650(uint32_t value);

/* 0x48E660 (cdecl, one stack argument; ret 0; returns the argument + 4 in eax). */
uint32_t CC_CDECL S4R_ReturnFirstArgumentPlus4_48E660(uint32_t value);

/* 0x48E670 (cdecl, one stack argument; ret 0; returns the argument + 8 in eax). */
uint32_t CC_CDECL S4R_ReturnFirstArgumentPlus8_48E670(uint32_t value);

/* 0x48FBB0 (no arguments; ret 0; returns false in al). */
bool CC_CDECL S4R_ReturnFalse_48FBB0(void);

/* 0x497500 (thiscall, one stack argument: the flags, bit 0 = delete; ret 4; returns this in eax): the string at this is released
 * (0x4961E0), then this is freed through operator delete (0x5AFEF6) when bit 0 of the flags is set. The owning class is not known. */
void *CC_THISCALL S4R_ReleaseStringAndDeleteIfFlagged_497500(void *self, uint32_t flags);

/* 0x49A720 (thiscall, one stack argument; ret 4; returns the argument in eax): the dword at this+8 becomes the argument. */
uint32_t CC_THISCALL S4R_StoreArgumentAtOffset8_49A720(void *self, uint32_t value);

/* 0x49A950 (thiscall, no arguments; ret 0; returns bool in al): the word at this+0xAC is not zero. Called by CStorageBuildingRole_Keys. */
bool CC_THISCALL S4R_IsWordAtOffsetACNonZero_49A950(void *self);

/* 0x496400 (thiscall, two stack arguments; ret 8): no code and no effect. Called by game code at 0x495F27 (the caller reads no eax). */
void CC_THISCALL S4R_NoOpTwoArguments_496400(void *self, uint32_t first, uint32_t second);

/* 0x4A4D80 (thiscall, no arguments; ret 0): the expiry handler of CFutureEvents kind 0 (kExpireHandlers[0]; 0x6501BC in the exe): no code. */
void CC_THISCALL S4R_CFutureEventsExpireKind0_4A4D80(void *record);

/* 0x4A2060 (stdcall, two stack arguments; ret 8; returns 0 in eax): the direction function stub of CEffects::Record (+0x14). */
uint32_t CC_STDCALL S4R_CEffectsDirectionStub_4A2060(uint32_t firstWord, uint32_t secondWord);

/* 0x4A2150 (stdcall, one stack argument; ret 4): the draw handler of the unfilled entry kind (CEffects kKindUnfilled): no code. */
void CC_STDCALL S4R_CEffectsUnfilledKindHandler_4A2150(uint32_t argument);

#endif
