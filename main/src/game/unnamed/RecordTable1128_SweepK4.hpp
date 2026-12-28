/* game/unnamed/RecordTable1128_SweepK4.hpp - accessors of a table of 0x1128-byte records (no owner class is known; the object is the
 * pointer in ecx, the record index is the first stack argument, and record i starts at 0x1128 * i from the object).
 *   0x4B8F60 0x4B9000 0x4B9180 0x4B9400 0x4B9590 0x4B9760 0x4B9800: dword at +0xAB4, +0xB64, +0x118, +0x610, +0x8B0, +0xB80, +0xB9C
 *   0x4B9160 0x4B9730 0x4B9870 0x4B9910 0x4B99F0 0x4B9A90: dword number j (second argument) at +4, +0xB68, +0xC20, +0xD30, +0xE44, +0xF54
 *   0x4B95B0: byte number j at +0xBCC
 *   0x4BA260: setter, dword at +0x106C = second argument
 * The index is 32-bit as in the original (lea/shl wrap). Names describe the layout only: the meaning of the fields is not known. */
#ifndef S4R_GAME_UNNAMED_RECORDTABLE1128_SWEEPK4_HPP
#define S4R_GAME_UNNAMED_RECORDTABLE1128_SWEEPK4_HPP

#include "msvc6.h"

/* 0x4B8F60 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtAB4(void *table, uint32_t recordIndex);
/* 0x4B9000 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB64(void *table, uint32_t recordIndex);
/* 0x4B9180 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt118(void *table, uint32_t recordIndex);
/* 0x4B9400 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt610(void *table, uint32_t recordIndex);
/* 0x4B9590 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAt8B0(void *table, uint32_t recordIndex);
/* 0x4B9760 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB80(void *table, uint32_t recordIndex);
/* 0x4B9800 (thiscall, one argument: the record index; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordAtB9C(void *table, uint32_t recordIndex);

/* 0x4B9160 (thiscall, two arguments: record index, dword number; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAt4(void *table, uint32_t recordIndex, uint32_t dwordNumber);
/* 0x4B9730 (thiscall, two arguments: record index, dword number; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtB68(void *table, uint32_t recordIndex, uint32_t dwordNumber);
/* 0x4B9870 (thiscall, two arguments: record index, dword number; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtC20(void *table, uint32_t recordIndex, uint32_t dwordNumber);
/* 0x4B9910 (thiscall, two arguments: record index, dword number; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtD30(void *table, uint32_t recordIndex, uint32_t dwordNumber);
/* 0x4B99F0 (thiscall, two arguments: record index, dword number; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtE44(void *table, uint32_t recordIndex, uint32_t dwordNumber);
/* 0x4B9A90 (thiscall, two arguments: record index, dword number; ret 8; returns eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_DwordNumberAtF54(void *table, uint32_t recordIndex, uint32_t dwordNumber);
/* 0x4B95B0 (thiscall, two arguments: record index, byte number; ret 8; returns the byte zero-extended in eax) */
uint32_t CC_THISCALL S4R_RecordTable1128_ByteNumberAtBCC(void *table, uint32_t recordIndex, uint32_t byteNumber);
/* 0x4BA260 (thiscall, two arguments: record index, value; ret 8; stores the value, returns nothing) */
void CC_THISCALL S4R_RecordTable1128_SetDwordAt106C(void *table, uint32_t recordIndex, uint32_t value);

#endif
