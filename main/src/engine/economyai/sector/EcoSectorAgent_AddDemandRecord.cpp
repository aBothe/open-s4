/*
 * EcoSectorAgent_AddDemandRecord.cpp - 0x198034A0 of EconomyAI.dll (EcoSectorAgent::AddDemandRecord, a name guess; vtable slot 32
 * of 0x1981609C). The thunk at the bottom keeps the calling convention and ret 0 of the original entry.
 */
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorAgent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x1980DDC0 (thiscall with the storage as this, one stack argument; ret 4; returns eax). Not rebuilt: called by address.
 * Its result is the id of the demand record's first kind (a guess from the use). */
using StorageKindIdFn = int32_t(CC_THISCALL *)(void *storage, int32_t argument);

constexpr int32_t kStorageKindIdArgument = 0x15;
constexpr int32_t kDemandRecordSecondValue = 9;
constexpr uint32_t kDemandRecordAllocationSize = 0x70;

} /* namespace */

/* 0x198034A0 (thiscall, no arguments; ret 0; returns al = 0):
 *   kindId = 0x1980DDC0(storage, 0x15)
 *   demand = new(0x70) ? EcoDemandRecord::Construct(idAt0C, 9, 0x15, kindId, 0, 0) : 0
 *   valueAt20 = storage->AddRecord(demand); phase14 = 1; return false
 * The original's exception frame (it frees nothing on the normal path) is not reproduced. The record is passed to AddRecord
 * as EcoSectorRecord, as RecomputeCellRecords does. */
bool EcoSectorAgent::AddDemandRecord()
{
    const auto storageKindId = reinterpret_cast<StorageKindIdFn>(static_cast<uintptr_t>(0x1980DDC0u));
    const int32_t kindId = storageKindId(storage, kStorageKindIdArgument);

    void *block = EconomyNew(kDemandRecordAllocationSize);
    EcoDemandRecord *demand = nullptr;
    if (block != nullptr) {
        demand = static_cast<EcoDemandRecord *>(block)->Construct(idAt0C, kDemandRecordSecondValue, kStorageKindIdArgument, kindId, 0, 0);
    }
    valueAt20 = storage->AddRecord(reinterpret_cast<EcoSectorRecord *>(demand));
    phase14 = 1;
    return false;
}

/* ---- thunk: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoSectorAgent_AddDemandRecord(EcoSectorAgent *self)
{
    const bool result = self->AddDemandRecord();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
