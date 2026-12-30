/*
 * EcoSectorStorage_InitialRecords.cpp - the record setup of the storage object (0x1980AAD0, thiscall, no arguments; ret 0), which
 * Initialize runs. The listing's entry 0x1980AAB0 is a jump to 0x1980AAC0 (a static object's jump chain) and is not ported.
 * The exception frame of the listing (its handler 0x198155F9) is not reproduced: it only cleans up a failed construction; the
 * normal path is the same. Each record is allocated; when the allocation succeeded, its constructor runs; otherwise null is
 * passed on. Every record is then added with AddRecord, in the order of the listing.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"

namespace engine::economyai {

namespace {

/* operator new of the record's size, then the constructor when the block is not null; a null block is passed on */
template <class Record, class... Arguments>
Record *NewRecord(Arguments... arguments)
{
    void *const block = operator new(sizeof(Record));
    return block != nullptr ? ::new (block) Record(arguments...) : nullptr;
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

    AddRecord(NewRecord<EcoKindEightRecord>());
    AddRecord(NewRecord<EcoGoalSlots>());
    AddRecord(NewRecord<EcoPackedKeyList>());

    AddRecord(NewRecord<EcoTaskRecord>(0x70));
    AddRecord(NewRecord<EcoTaskRecord>(0x60));
    AddRecord(NewRecord<EcoTaskRecord>(0));
    AddRecord(NewRecord<EcoTaskRecord>(0x10));
    AddRecord(NewRecord<EcoTaskRecord>(0x20));
    AddRecord(NewRecord<EcoTaskRecord>(-3));
    AddRecord(NewRecord<EcoTaskRecord>(-4));
    AddRecord(NewRecord<EcoTaskRecord>(0x30));
    AddRecord(NewRecord<EcoTaskRecord>(0x40));
    AddRecord(NewRecord<EcoTaskRecord>(-2));
    AddRecord(NewRecord<EcoTaskRecord>(-6));
    AddRecord(NewRecord<EcoTaskRecord>(0x50));

    AddRecord(NewRecord<EcoKindFourRecord>(0x20, 0));
    AddRecord(NewRecord<EcoKindFourRecord>(7, 0));
    AddRecord(NewRecord<EcoKindFourRecord>(0x22, 0));

    if (kind == kStorageKindTwo) {
        AddRecord(NewRecord<EcoKindFourRecord>(0x23, 0));
    }
    if (kind == kStorageKindZero) {
        AddRecord(NewRecord<EcoKindFourRecord>(0x25, 0));
    }
    if (kind == kStorageKindOne) {
        AddRecord(NewRecord<EcoKindFourRecord>(0x17, 0));
    }
    if (kind == kStorageKindFour) {
        AddRecord(NewRecord<EcoKindFourRecord>(0x29, 0));
    }

    AddRecord(NewRecord<EcoKindFourRecord>(0x0E, 0));
    AddRecord(NewRecord<EcoKindFourRecord>(0x09, 0));
    AddRecord(NewRecord<EcoKindFourRecord>(0x18, 0));
    AddRecord(NewRecord<EcoKindFourRecord>(0x0B, 0));
}

void CC_THISCALL S4R_EcoSectorStorage_AddInitialRecords(EcoSectorStorage *self)
{
    self->AddInitialRecords();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
