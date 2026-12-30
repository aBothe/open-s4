/*
 * EcoSectorStorage_Kind2Count.cpp - the count of kind 2 records by their +0x54 entry (EconomyAI.dll, 0x1980DB90). Ported here:
 * 0x1980DB90.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the record kind counted here */
constexpr int32_t kCountedKind = 2;

} /* namespace */

/* 0x1980DB90 (thiscall, one argument: key54; ret 4; returns eax): counts the records of the list (records, head at +0) whose
 * subKind is not the excluded one, whose kind is kCountedKind and whose mode (+0x54) equals key54. */
int32_t EcoSectorStorage::CountKind2RecordsByKey54(int32_t key54)
{
    int32_t count = 0;
    for (EcoListNode *node = records->First(); node != nullptr; node = node->next) {
        const EcoSectorRecord *const record = static_cast<const EcoSectorRecord *>(node);
        if (record->subKind == EcoSectorRecord::kExcludedSubKind)
            continue;
        if (record->kind != kCountedKind)
            continue;
        if (static_cast<const EcoModeTask *>(record)->mode == key54)
            ++count;
    }
    return count;
}

} /* namespace engine::economyai */
