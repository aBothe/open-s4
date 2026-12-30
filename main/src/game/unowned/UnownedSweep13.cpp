/* game/unowned/UnownedSweep13.cpp - the functions of sweep 13 with no identified owner (see UnownedSweep13.hpp). Every function
 * here keeps the original's argument order, its ret size and its eax result, where a caller could read it. */
#include "game/roles/ISettlerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/unowned/UnownedSweep13.hpp"

#include "game/map/Landscape.hpp"
#include "game/simulation/AddToOwnerBucket.hpp"
#include "msvc6_vector.h"
#include "game/animals/AnimalSpots.hpp"
#include "game/animals/CAnimalManager.hpp"

namespace game::unowned {

/* 0x413A30 (thiscall, one argument: the record; ret 4; eax = the result of the slot) */
uint32_t StoreRecordAndCallSlot32(void *self, void *record)
{
    uint8_t *bytes = static_cast<uint8_t *>(self);
    *reinterpret_cast<void **>(bytes + 0x58) = record;
    void *recordTarget = *reinterpret_cast<void **>(static_cast<uint8_t *>(record) + 4);
    *reinterpret_cast<uint32_t *>(bytes + 0x5C) = *reinterpret_cast<uint32_t *>(recordTarget);
    return ((uint32_t(CC_THISCALL *)(void *, uint32_t))VFUNC(self, 32))(self, 1u);
}

/* 0x415B60 (thiscall, four arguments; ret 0x10; eax result). cellKind is the cell kind (its high nibble is compared), blockColumn the column and blockRow
 * the row of the 16-cell grid: the block origin is (width * blockRow + blockColumn) * 16 + width + 1 (the listing reads blockColumn at [esp+0x30] and blockRow at
 * [esp+0x34] before the first imul). The cell array is read through its pointer global at each cell, as the original does; the three
 * helpers are called by address. */
uint32_t ScanCellBlockForPlacement(void *self, int32_t animalKind, int32_t cellKind, int32_t blockColumn, int32_t blockRow)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    uint32_t rowFirstCell = (width * static_cast<uint32_t>(blockRow) + static_cast<uint32_t>(blockColumn)) * 16u + width + 1u;

    for (uint32_t row = 1; row < 15; ++row) {
        uint32_t cell = rowFirstCell;
        for (uint32_t column = 1; column < 15; ++column, ++cell) {
            const uint8_t *cellBytes = game::map::Landscape::Get().Bytes();
            const uint32_t kindNibble = static_cast<uint32_t>(cellBytes[cell * 4 + 1] & 0xF0);
            if (static_cast<int32_t>(kindNibble) != cellKind) {
                continue;
            }
            const bool accepted = S4R_CellIsFree(static_cast<int>(cell)) /* 0x4177B0: self in ecx is not read */;
            if (!accepted) {
                continue;
            }
            const uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();
            if ((cellFlags[cell] & 1) != 0) {
                continue;
            }
            const uint16_t *cellWords = game::map::Landscape::Get().CellWords();
            if (cellWords[cell] == 0) {
                const uint32_t placeFirst = static_cast<uint32_t>(blockColumn) * 16u + column;
                const uint32_t placeSecond = static_cast<uint32_t>(blockRow) * 16u + row;
                return reinterpret_cast<uint32_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t)>(&S4R_CAnimalManager_PlaceAnimal)( /* 0x415890 */
                    self, static_cast<int32_t>(placeFirst), static_cast<int32_t>(placeSecond), animalKind);
            }
        }
        rowFirstCell += width;
    }
    return rowFirstCell;
}

/* 0x420490 (thiscall, one argument: the pointer to a byte; ret 4; returns this) */
void *InitEmptyVectorWithAllocatorByte(void *self, const uint8_t *allocatorByte)
{
    msvc6::Vector<uint8_t> *vector = static_cast<msvc6::Vector<uint8_t> *>(self);
    vector->alloc = *allocatorByte;
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
    return self;
}

/* 0x420600 (thiscall, the grid in ecx, one unused argument; ret 4; eax = 0x50 after the last row) */
uint32_t DumpGridRowsIntoBuffer(const uint8_t *grid, uint32_t unusedArgument)
{
    (void)unusedArgument;
    uint8_t buffer[0x50];
    uint32_t column = 0;
    for (uint32_t row = 0; row < 0x50; ++row) {
        for (column = 0; column < 0x50; ++column) {
            buffer[column] = (grid[row + column * 0x50] == 1) ? '1' : '0';
        }
    }
    (void)buffer;
    return column;
}

/* 0x42E640 (thiscall, two arguments: the target and the value; ret 8; eax = the counter after the step) */
uint32_t DecrementCounterAfterSlot16(void *self, void *target, uint32_t value)
{
    ((void(CC_THISCALL *)(void *, uint32_t))VFUNC(target, 16))(target, value);
    uint8_t *bytes = static_cast<uint8_t *>(self);
    uint32_t counter = *reinterpret_cast<uint32_t *>(bytes + 0x18C);
    if (static_cast<int32_t>(counter) > 0) {
        counter -= 1;
        *reinterpret_cast<uint32_t *>(bytes + 0x18C) = counter;
    }
    return counter;
}

/* 0x443580 (thiscall, one unused argument; ret 4; bool in al) */
bool ScanIndexedRecordsWithinLimits(void *self, uint32_t unusedArgument)
{
    (void)unusedArgument;
    uint8_t *bytes = static_cast<uint8_t *>(self);
    uint16_t *begin = *reinterpret_cast<uint16_t **>(bytes + 0x188);
    if (begin == nullptr) {
        return true;
    }
    const int32_t byteCount = static_cast<int32_t>(*reinterpret_cast<uintptr_t *>(bytes + 0x18C) -
                                                   reinterpret_cast<uintptr_t>(begin));
    const uint32_t wordCount = static_cast<uint32_t>(byteCount >> 1);
    void *const *recordTable = reinterpret_cast<void *const *>(game::simulation::CObjectList::Instance().entries);
    for (uint32_t index = 0; index < wordCount; ++index) {
        const uint32_t recordId = begin[index];
        const uint8_t *record = static_cast<const uint8_t *>(recordTable[recordId]);
        if (record[0x45] <= record[0x46]) {
            return false;
        }
    }
    return true;
}

/* 0x459770 (thiscall, one argument: the target; ret 4; eax result) */
uint32_t ForwardToSlot20WhenNonNull(void *self, void *target)
{
    uint32_t result = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(target));
    if (target != nullptr) {
        /* self is a settler's role; slot 20 takes the argument as its kind. It returns nothing and no caller reads a result. */
        static_cast<game::roles::ISettlerRole *>(self)->VirtualSetByKind(static_cast<int>(result), 0xFFFF);
    }
    return result;
}

/* 0x46BD90 (thiscall, four arguments; ret 0x10; eax result). The arguments reach AddToOwnerBucket as pairA = 1, pairB = 2, owner = 3,
 * counterKindArg = 0x406, productKind = 4, weightFlag = 0 (the stack order of the listing). */
uint32_t ForwardAddToOwnerBucketKind406(void *self, uint32_t argument1, uint32_t argument2, uint32_t argument3, uint32_t argument4)
{
    return game::simulation::AddToOwnerBucket(self, argument1, argument2, argument3, 0x406u, argument4, 0u);
}

}  // namespace game::unowned

uint32_t CC_THISCALL S4R_StoreRecordAndCallSlot32(void *self, void *record)
{
    const uint32_t result = game::unowned::StoreRecordAndCallSlot32(self, record);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_ScanCellBlockForPlacement(void *self, int32_t animalKind, int32_t cellKind, int32_t blockColumn, int32_t blockRow)
{
    const uint32_t result = game::unowned::ScanCellBlockForPlacement(self, animalKind, cellKind, blockColumn, blockRow);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_InitEmptyVectorWithAllocatorByte(void *self, const uint8_t *allocatorByte)
{
    void *result = game::unowned::InitEmptyVectorWithAllocatorByte(self, allocatorByte);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_DumpGridRowsIntoBuffer(const uint8_t *grid, uint32_t unusedArgument)
{
    const uint32_t result = game::unowned::DumpGridRowsIntoBuffer(grid, unusedArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_DecrementCounterAfterSlot16(void *self, void *target, uint32_t value)
{
    const uint32_t result = game::unowned::DecrementCounterAfterSlot16(self, target, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_ScanIndexedRecordsWithinLimits(void *self, uint32_t unusedArgument)
{
    const bool result = game::unowned::ScanIndexedRecordsWithinLimits(self, unusedArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_ForwardToSlot20WhenNonNull(void *self, void *target)
{
    const uint32_t result = game::unowned::ForwardToSlot20WhenNonNull(self, target);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_ForwardAddToOwnerBucketKind406(void *self, uint32_t argument1, uint32_t argument2, uint32_t argument3, uint32_t argument4)
{
    const uint32_t result = game::unowned::ForwardAddToOwnerBucketKind406(self, argument1, argument2, argument3, argument4);
    S4R_NO_TAIL_JUMP();
    return result;
}
