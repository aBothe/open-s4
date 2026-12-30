/* game/unowned/UnownedSweep13.hpp - functions of sweep 13 whose owner class is not identified (free functions, neutral names).
 * Each keeps the binary's calling convention and its ret size; the thunks are declared at the bottom. Callees are called by their
 * original addresses (the comments give them). */
#ifndef S4R_GAME_UNOWNED_UNOWNEDSWEEP13_HPP
#define S4R_GAME_UNOWNED_UNOWNEDSWEEP13_HPP

#include "msvc6.h"

namespace game::unowned {

/* 0x415B60 (thiscall, four arguments animalKind to blockRow; ret 0x10; eax result): scans a 14 by 14 block of the cell array: the block starts at
 * 16 * (width * blockColumn + cellKind) + width + 1 and moves by the width per row. A cell whose kind nibble equals cellKind, that 0x4177B0 (thiscall, one
 * argument: the cell) accepts, whose flag byte has bit 0x01 clear and whose word in the cell words is 0 is placed by 0x415890 (thiscall:
 * 16 * blockColumn + column, 16 * blockRow + row, animalKind; ret 0xC) and the scan ends with its result. Without a placement the result is the block's next
 * row start. The name is a guess. */
uint32_t ScanCellBlockForPlacement(void *self, int32_t animalKind, int32_t cellKind, int32_t blockColumn, int32_t blockRow);

/* 0x420490 (thiscall, one argument: the pointer to a byte; ret 4; returns this): the byte becomes the allocator byte of an empty
 * msvc6::Vector (first, last and end are zero). The owner is not identified; CBuilding inlines the same code. */
void *InitEmptyVectorWithAllocatorByte(void *self, const uint8_t *allocatorByte);

/* 0x420600 (thiscall, the grid in ecx, one unused argument; ret 4; eax result): writes the 80 by 80 grid of bytes as '1' and '0' into an
 * 80 byte buffer on the stack, row by row. The row index is not added to the buffer position, so each row overwrites the same buffer
 * (bug of the original kept). Nothing else is written; the result is 0x50. */
uint32_t DumpGridRowsIntoBuffer(const uint8_t *grid, uint32_t unusedArgument);

/* 0x443580 (thiscall, one unused argument; ret 4; bool in al): the vector of words at +0x188 (begin) and +0x18C (end) holds record ids
 * (the table at 0x738A4C of dword pointers). Returns false at the first record whose byte +0x45 is at most its byte +0x46 (unsigned
 * compare, the listing's jbe); true when none fails or the vector is empty. (The listing is the authority: the text of an earlier
 * note had this reversed.) */
bool ScanIndexedRecordsWithinLimits(void *self, uint32_t unusedArgument);

/* 0x459770 (thiscall, one argument: the target; ret 4; eax result): when the target is not null, vtable slot 20 of self runs with
 * (target, 0xFFFF); the result is that call's, or the target (0) when it is null. The target method is not named. */
uint32_t ForwardToSlot20WhenNonNull(void *self, void *target);

/* 0x46BD90 (thiscall, four arguments; ret 0x10; eax result): AddToOwnerBucket (game::simulation, 0x46BD00) with the arguments 1, 2 and 3,
 * the counter kind 0x406, the fourth argument and the weight flag 0. Returns its result. */
uint32_t ForwardAddToOwnerBucketKind406(void *self, uint32_t argument1, uint32_t argument2, uint32_t argument3, uint32_t argument4);

}

/* the hook thunks (binary signatures; ret sizes as above) */
uint32_t CC_THISCALL S4R_ScanCellBlockForPlacement(void *self, int32_t animalKind, int32_t cellKind, int32_t blockColumn, int32_t blockRow);             /* 0x415B60 (ret 0x10) */
void *CC_THISCALL S4R_InitEmptyVectorWithAllocatorByte(void *self, const uint8_t *allocatorByte);                             /* 0x420490 (ret 4) */
uint32_t CC_THISCALL S4R_DumpGridRowsIntoBuffer(const uint8_t *grid, uint32_t unusedArgument);                               /* 0x420600 (ret 4) */
bool CC_THISCALL S4R_ScanIndexedRecordsWithinLimits(void *self, uint32_t unusedArgument);                                    /* 0x443580 (ret 4) */
uint32_t CC_THISCALL S4R_ForwardToSlot20WhenNonNull(void *self, void *target);                                               /* 0x459770 (ret 4) */
uint32_t CC_THISCALL S4R_ForwardAddToOwnerBucketKind406(void *self, uint32_t argument1, uint32_t argument2, uint32_t argument3, uint32_t argument4); /* 0x46BD90 (ret 0x10) */

#endif
