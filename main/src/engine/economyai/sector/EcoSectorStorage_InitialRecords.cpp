/*
 * EcoSectorStorage_InitialRecords.cpp - the record setup of the storage object (0x1980AAD0, thiscall, no arguments; ret 0), which
 * Initialize runs. The listing's entry 0x1980AAB0 is a jump to 0x1980AAC0 (a static object's jump chain) and is not ported.
 * The exception frame of the listing (its handler 0x198155F9) is not reproduced: it only cleans up a failed construction; the
 * normal path is the same. Each record is allocated; when the allocation succeeded, its constructor runs and returns the
 * record (eax); otherwise null is passed on. Every record is then added with AddRecord, in the order of the listing. The
 * constructors 0x19805220, 0x19802F30 and 0x19804440 and 0x198059D0 are called by address (they are in other ports).
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"

namespace engine::economyai {

namespace {

/* a constructor with no argument after the block (thiscall, ret 0; eax is returned as it is) */
using ConstructNoArgumentFn = void *(CC_THISCALL *)(void *self);

/* a constructor with two stack arguments after the block (thiscall, ret 8; eax is returned as it is) */
using ConstructTwoArgumentsFn = void *(CC_THISCALL *)(void *self, int32_t first, int32_t second);

/* 0x19805220 is called as an allocation's constructor: EconomyNew(size), then the constructor when the block is not null */
void *NewRecordNoArgument(uint32_t size, uintptr_t constructorAddress)
{
    void *block = EconomyNew(size);
    if (block == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<ConstructNoArgumentFn>(constructorAddress)(block);
}

/* the constructor 0x198059D0 with its two arguments (the first is the one the listing pushes last) */
void *NewRecordTwoArguments(uint32_t size, uintptr_t constructorAddress, int32_t first, int32_t second)
{
    void *block = EconomyNew(size);
    if (block == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<ConstructTwoArgumentsFn>(constructorAddress)(block, first, second);
}

/* EcoTaskRecord::ConstructWithArgument (hooked: the rebuilt member) on a block of size bytes */
void *NewTaskRecord(uint32_t size, int32_t argument)
{
    void *block = EconomyNew(size);
    if (block == nullptr) {
        return nullptr;
    }
    return static_cast<EcoTaskRecord *>(block)->ConstructWithArgument(argument);
}

/* the record kinds that the storage object's kind (+0x18) selects in the setup */
constexpr int32_t kStorageKindZero = 0;
constexpr int32_t kStorageKindOne = 1;
constexpr int32_t kStorageKindTwo = 2;
constexpr int32_t kStorageKindFour = 4;

} /* namespace */

/* 0x1980AAD0 (thiscall, no arguments; ret 0) */
void EcoSectorStorage::AddInitialRecords()
{
    recordCursor = 0;
    counter = 0;

    void *listBlock = EconomyNew(0x0C);
    if (listBlock != nullptr) {
        static_cast<EcoNodeList *>(listBlock)->Construct();
    }
    records = static_cast<EcoNodeList *>(listBlock);

    AddRecord(static_cast<EcoSectorRecord *>(NewRecordNoArgument(0x44, 0x19805220u)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordNoArgument(0x14C, 0x19802F30u)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordNoArgument(0x70, 0x19804440u)));

    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x70)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x60)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x10)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x20)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, -3)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, -4)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x30)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x40)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, -2)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, -6)));
    AddRecord(static_cast<EcoSectorRecord *>(NewTaskRecord(0x64, 0x50)));

    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x20, 0)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 7, 0)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x22, 0)));

    if (kind == kStorageKindTwo) {
        AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x23, 0)));
    }
    if (kind == kStorageKindZero) {
        AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x25, 0)));
    }
    if (kind == kStorageKindOne) {
        AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x17, 0)));
    }
    if (kind == kStorageKindFour) {
        AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x29, 0)));
    }

    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x0E, 0)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x09, 0)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x18, 0)));
    AddRecord(static_cast<EcoSectorRecord *>(NewRecordTwoArguments(0x44, 0x198059D0u, 0x0B, 0)));
}

void CC_THISCALL S4R_EcoSectorStorage_AddInitialRecords(EcoSectorStorage *self)
{
    self->AddInitialRecords();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
