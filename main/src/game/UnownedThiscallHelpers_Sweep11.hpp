/* game/UnownedThiscallHelpers_Sweep11.hpp - three thiscall functions of the exe whose owner is not known (0x50C720, 0x50CCB0,
   0x5232C0). They are free functions with neutral names; `self` is the object the original gets in ecx. The field offsets
   are the original's. Definitions in UnownedThiscallHelpers_Sweep11.cpp. */
#ifndef S4R_GAME_UNOWNEDTHISCALLHELPERS_SWEEP11_HPP
#define S4R_GAME_UNOWNEDTHISCALLHELPERS_SWEEP11_HPP

#include "msvc6.h"

/* 0x50C720 (thiscall, two stack arguments: column and flag; ret 8; returns eax): LookupCellWord (0x508E00, the rebuilt
   S4R_LookupCellWord) with the row read from self + 0xC, then the column and the flag. The result is eax unchanged. */
uint32_t CC_THISCALL S4R_CellWordAtSelfRow_50C720(void *self, uint32_t column, uint32_t flag);

/* 0x50CCB0 (thiscall, no arguments; plain ret): calls virtual slot 8 (the byte offset 0x20) without arguments on each object of
   the pointer list: the count is the dword at self + 0x48 (read again after every call), the pointers start at self + 0x4C. */
void CC_THISCALL S4R_CallSlot8OnListed_50CCB0(void *self);

/* 0x5232C0 (thiscall, one stack argument: the mask byte; ret 4; returns eax): the number of the 0x8000 bytes that start at
   self + 4 whose bits under the mask are all set ((byte & mask) == mask). */
int32_t CC_THISCALL S4R_CountBytesWithMask_5232C0(void *self, uint8_t mask);

#endif
