/**
 * @file Sweep5_Accessors.hpp
 * @brief Declarations of the small accessors of Sweep5_Accessors.cpp (free functions, global namespace).
 */

#ifndef SWEEP5_ACCESSORS_HPP
#define SWEEP5_ACCESSORS_HPP

#include "msvc6.h"

uint32_t CC_CDECL S4R_RecordTableFirstDword_4F3140(uint32_t index);
uint32_t CC_CDECL S4R_RecordTableFirstDword_4F3160(uint32_t index);
uint32_t CC_CDECL S4R_RecordTableFirstDword_4F3180(uint32_t index);
uint32_t CC_THISCALL S4R_ElementCountOfPointerRange_4F6770(uint32_t *self);
uint32_t CC_CDECL S4R_EntryByteAtOffset0A_5082A0(uint32_t index);
uint32_t CC_CDECL S4R_DwordTableAtBPlus14A_5154C0(uint32_t a, uint32_t b);
uint32_t CC_THISCALL S4R_DwordAtRecordOffset10_573470(uint8_t *self, uint32_t index);
int32_t CC_CDECL S4R_CounterIncrementCapped_572BF0();
void CC_CDECL S4R_SetFlagWhenA32A3CNonZero_56DA40();
void CC_CDECL S4R_CopyPairIfTargetNonNull_4FD3A0(uint32_t *target, const uint32_t *source);
uint32_t CC_STDCALL S4R_WordTableAt21Times_4FBB20(int32_t a, uint32_t b, uint32_t c);

#endif
