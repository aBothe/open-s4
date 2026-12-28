/* game/unnamed/Sweep9_Helpers.hpp - helpers of the sweep K=9 whose owner is not known (the name describes the code). Each hook entry names
 * the original address. No class owns these records: the 16-byte records and the dword blocks are read at fixed offsets only. */
#ifndef S4R_GAME_UNNAMED_SWEEP9_HELPERS_HPP
#define S4R_GAME_UNNAMED_SWEEP9_HELPERS_HPP

#include "msvc6.h"

namespace game::unnamed {

/* 0x4F7680 and 0x4F76A0 (thiscall, no arguments; plain ret): the constructor of a 16-byte record of a vector. The byte at +0 is set
   from the top byte of the record's own address (the original reads an uninitialised stack slot there, see the .cpp), the dwords at
   +4, +8 and +0xC are zeroed. */
void ResetSixteenByteRecord(void *record);

/* 0x4FE1A0 (offset 4), 0x501610 (offset 4) and 0x507B70 (offset 0xC) (thiscall, no arguments; plain ret): the dword block at
   record + offset is deleted (cdecl delete, 0x5AFEF6), then that dword and the two after it are zeroed. These are also the unwind
   actions that the EH funclets of the callers jump to, with ecx = the record. */
void ReleaseDwordBlock(void *record, uint32_t offset);

/* 0x503E20 (stdcall, one stack argument: the object; ret 4; returns eax of 0x508330): when bit 0x1000 of the object's dword at +0x38
   is set, 0x508330 is called with the dwords at +0x3C and +0x40; otherwise with 0 and 0 (both cdecl, called by address). */
uint32_t ObjectFlagPairCall(const void *object);

/* 0x5057E0 (thiscall, two stack arguments a and b; ret 8; returns eax of the callee): calls the function pointer at self+0x30 with
   ecx = self+0x34 + self+0x24 and the arguments b, a pushed in that order. The callee pops its two arguments (stdcall or thiscall), so
   the ret 8 pops only this function's own. The owner of the object is not known. */
uint32_t ForwardThroughStoredPointer(void *self, uint32_t a, uint32_t b);

} /* namespace game::unnamed */

/* hook entries (the thunks name the original address) */
void CC_STDCALL S4R_FillDwords_4F67D0(uint32_t destination, uint32_t count, const uint32_t *valuePointer); /* 0x4F67D0 (ret 0xC) */
uint32_t CC_THISCALL S4R_ResetSixteenByteRecord_4F7680(void *record);   /* 0x4F7680 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_ResetSixteenByteRecord_4F76A0(void *record);   /* 0x4F76A0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_ReleaseDwordBlockAt4_4FE1A0(void *record);     /* 0x4FE1A0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_ReleaseDwordBlockAt4_501610(void *record);     /* 0x501610 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_ReleaseDwordBlockAtC_507B70(void *record);     /* 0x507B70 (thiscall, ret 0) */
uint32_t CC_STDCALL S4R_ObjectFlagPairCall_503E20(const void *object); /* 0x503E20 (stdcall, ret 4) */
uint32_t CC_THISCALL S4R_ForwardThroughStoredPointer_5057E0(void *self, uint32_t a, uint32_t b); /* 0x5057E0 (thiscall, ret 8) */

#endif
