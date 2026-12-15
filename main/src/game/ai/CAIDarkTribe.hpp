/* game/ai/CAIDarkTribe.hpp - CAIDarkTribe (vtable 0x5F5790, the Dark Tribe's AI owner). Rebuilt hook entries; the object's
   layout is not modelled yet (the fields are read by their offsets in CAIDarkTribe.cpp): the list head at +0x206C (nodes:
   next +0, prev +4, id +8), the count at +0x2070 and a flag byte at +0x24. */
#ifndef S4R_CAIDARKTRIBE_HPP
#define S4R_CAIDARKTRIBE_HPP

#include "msvc6.h"
#include "util/DwordVector.hpp"

#define VTBL_CAIDarkTribe ((const void *)0x005F5790)

/* the 8-byte records at +0x2028 (two dwords each, the first the position, the second the flag word): VC6 layout of
 * msvc6::Vector over a 64-bit element. Not a named type: the rebuilt code reads the two dwords by their offsets. */
using CellRecordVector = msvc6::Vector<uint64_t>;

/* hook entry points (CAIDarkTribe.cpp) */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind); /* 0x4FF3B0 (slot 4, stdcall, ret 8) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot3(void *self); /* 0x4FF320 (slot 3, stdcall, ret 4: removes the entries of the first id) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_ListIdAt(void *self, int32_t index); /* 0x5005D0 (stdcall, ret 8: the id at an index, 0 when out of range) */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfValue(void *self, uint32_t value); /* 0x500460 (stdcall, ret 8: the index of the value in the vector at +0x203C, -1 when absent) */
bool CC_STDCALL S4R_CAIDarkTribe_EntryFlagged(void *self, const void *entry); /* 0x501350 (stdcall, ret 8: entry byte +0x27 bit 0, and one of bytes +0x21..+0x23) */
uint32_t *CC_CDECL S4R_DwordCopy_5019D0(const uint32_t *first, const uint32_t *last, uint32_t *dest); /* 0x5019D0 (cdecl, returns the end of dest) */
void CC_THISCALL S4R_Vector_417E10(void *self, uint32_t a, uint32_t b); /* 0x417E10 (thiscall, ret 8: does nothing) */
bool CC_STDCALL S4R_CAIDarkTribe_HasMarkedNeighbour_5012D0(void *area, int32_t x, int32_t y); /* 0x5012D0 (stdcall, ret 0xC: one of the six neighbours of (x, y) inside the area is not flagged and has byte +0x20 set) */
void CC_STDCALL S4R_CAIDarkTribe_Visit_4FFC90(void *self, uint32_t packed); /* 0x4FFC90 (stdcall, ret 8): visits the cell at the packed position and records its neighbours */
uint64_t CC_STDCALL S4R_CAIDarkTribe_Visit_4FFA10(void *self, uint32_t packed, uint32_t flagArg); /* 0x4FFA10 (stdcall, ret 0xC): the flagged or unflagged visit; the record of the cell below in edx:eax on one exit, 0 on the others */
uint64_t CC_STDCALL S4R_CAIDarkTribe_Slot6_4FEF10(void *self, int32_t x, int32_t y, uint32_t flagArg); /* 0x4FEF10 (slot 6, stdcall, ret 0x10): the list removal and the block visit; the visit record in edx:eax, see CAIDarkTribe.cpp */
uint32_t CC_STDCALL S4R_CAIDarkTribe_NeighbourFlagCount(uint32_t unused, int32_t x, int32_t y); /* 0x5013A0 (stdcall, ret 0xC: the six neighbours of (x, y) with cell flag bit 4) */
void CC_CDECL S4R_CopyDwordIfSet_501A00(uint32_t *dst, const uint32_t *src); /* 0x501A00 (cdecl: if dst, *dst = *src) */
void CC_STDCALL S4R_CAIDarkTribe_VectorRemoveAt_5004D0(void *self, int32_t index);
void CC_THISCALL S4R_CAIDarkTribe_ListStub_501720(void *self, uint32_t unusedA, uint32_t unusedB); /* 0x501720 (ret 8, empty) */
void CC_THISCALL S4R_CAIDarkTribe_ListErase_501730(void *self, uint32_t *outNext, uint32_t *node); /* 0x501730 (ret 8) */
void CC_THISCALL S4R_CAIDarkTribe_ListPopFront_501770(uint32_t *headSlot, uint32_t *outNode, uint32_t unused); /* 0x501770 (ret 8) */
void CC_STDCALL S4R_CAIDarkTribe_BaseReset_4FF920(void *self);
void CC_THISCALL S4R_CAIDarkTribe_Teardown_4FECF0(void *self); /* 0x4FECF0 (thiscall, ret 0): teardown (no SEH frame) */
void CC_STDCALL S4R_CAIDarkTribe_Slot0_4FEED0(void *self); /* 0x4FEED0 (slot 0, stdcall, ret 4): deleting destructor */
void CC_THISCALL S4R_CAIDarkTribe_CopyTail_5016E0(void *self, uint32_t *dest, uint32_t *begin); /* 0x5016E0 (thiscall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_IsNeighbourOffset_501410(uint32_t unusedA, int32_t x, int32_t y, int32_t tx, int32_t ty); /* 0x501410 (stdcall, ret 0x14) */ /* 0x4FF920 (stdcall, ret 4): zeroes the tables and clears four vectors */ /* 0x5004D0 (stdcall, ret 8: moves the last entry into index and shrinks the vector at +0x2058) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_EntryByteSum(void *unused, const uint8_t *entry); /* 0x501380 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfId(void *self, uint32_t value); /* 0x500600 (stdcall, ret 8: the index of value in the list, -1 when absent) */
int32_t CC_STDCALL S4R_CAIDarkTribe_NearestEntry(void *self); /* 0x500910 (stdcall, ret 4: the cursor search of the vector at +0x2058) */
uint32_t CC_STDCALL S4R_CAIDarkTribe_Slot2_4FF040(void *self, uint32_t packed); /* 0x4FF040 (slot 2, stdcall, ret 8) */
bool CC_STDCALL S4R_CAIDarkTribe_ScanBlockCells_500AA0(uint32_t a1, uint32_t blockX, uint32_t blockY, uint32_t unusedArg4, util::DwordVector *vec); /* 0x500AA0 (stdcall, ret 0x14) */

int32_t CC_STDCALL S4R_CAIDarkTribe_CellWordMinus1_500330(void *self, uint32_t pos); /* 0x500330 (stdcall, ret 8: the cell word minus 1) */
bool CC_STDCALL S4R_CAIDarkTribe_CellHasWord_500310(void *self, uint32_t pos); /* 0x500310 (stdcall, ret 8: the cell word is not -1) */
uint32_t CC_THISCALL S4R_CAIDarkTribe_RecordCount_501640(CellRecordVector *self); /* 0x501640 (thiscall, no arguments: the element count of the vector at +0x2028) */
void CC_STDCALL S4R_CAIDarkTribe_RemoveKeyed_500640(void *self, uint32_t key); /* 0x500640 (stdcall, ret 8: removes the list nodes of the entries whose key equals key) */
bool CC_STDCALL S4R_CAIDarkTribe_SetRecord_5001D0(void *self, int32_t index, const uint8_t *record); /* 0x5001D0 (stdcall, ret 0xC: replaces the record at index by the 6 bytes at record; returns false when index is outside) */
void CC_THISCALL S4R_CAIDarkTribe_AppendRecord_500180(void *self, const uint64_t *record); /* 0x500180 (thiscall, one stack argument, ret 4: appends the 8-byte record at the vector at +0x2028 and sets its cell word to the new count) */
void CC_STDCALL S4R_CAIDarkTribe_RemoveRecord_500260(void *self, int32_t index); /* 0x500260 (stdcall, ret 8: removes the record at index of the vector at +0x2028; the last one takes its place) */
void CC_STDCALL S4R_CAIDarkTribe_RemoveIndex_500360(void *self, int32_t index); /* 0x500360 (stdcall, ret 8: removes the entry at index from the two dword vectors and the list) */
int32_t CC_STDCALL S4R_CAIDarkTribe_IndexOfVectorValue_500560(void *self, uint32_t value); /* 0x500560 (stdcall, ret 8) */

#endif
