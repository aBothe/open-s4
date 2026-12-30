/*
 * EcoStorageScoring.hpp - four functions of the sector storage of EconomyAI.dll (image base 0x19800000) that work on the
 * production table: record creation, a centre point, a slot choice and a per-product scan. The class and member names are
 * guesses; the class has no state. The originals are thiscall members of the storage; here it is the first parameter.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSTORAGESCORING_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSTORAGESCORING_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoKindSlot;
class EcoSectorStorage;

class EcoStorageScoring {
public:
    /* 0x1980B370 (thiscall, no arguments; ret 0; returns 0 in eax): for each production row from 1 and each object the
     * evaluator's slot 40 lists for its product, adds a transport job (slot 17 below 100) and, when the row of (kind, product)
     * has a value at +0x38, a mode task. */
    static int32_t AddProductRecords(EcoSectorStorage &storage);

    /* 0x1980DDC0 (thiscall, one argument: code; ret 4; returns eax): a packed point for the codes 0x15 and 0x28..0x2A, the mean
     * of up to two points of CollectKeyedPairs; 0 when there is none. */
    static int32_t CentrePointForCode(EcoSectorStorage &storage, int32_t code);

    /* 0x1980D700 (thiscall, four arguments: the seven slots, the default result, a match key, a total; ret 0x10; returns eax):
     * gives each slot its share of its parent's weight in weightY and returns the index of the child slot with the largest
     * shortfall, or at once the index of a slot without weight and without pair. */
    static int32_t ChooseSlot(EcoSectorStorage &storage, EcoKindSlot *slots, int32_t defaultResult, int32_t matchKey,
                              int32_t *total);

    /* 0x1980D880 (thiscall, one argument: key; ret 4; returns eax): runs CollectKindSlotCells for the first product with that
     * match key, drops the cells and returns the out value. */
    static int32_t TotalForKey(EcoSectorStorage &storage, int32_t key);
};

/* hook thunks: the original calling convention and ret N of each entry (EcoStorageScoring.cpp) */
int32_t CC_THISCALL S4R_EcoStorageScoring_AddProductRecords(EcoSectorStorage *storage);
int32_t CC_THISCALL S4R_EcoStorageScoring_CentrePointForCode(EcoSectorStorage *storage, int32_t code);
int32_t CC_THISCALL S4R_EcoStorageScoring_ChooseSlot(EcoSectorStorage *storage, EcoKindSlot *slots, int32_t defaultResult,
                                                     int32_t matchKey, int32_t *total);
int32_t CC_THISCALL S4R_EcoStorageScoring_TotalForKey(EcoSectorStorage *storage, int32_t key);

} /* namespace engine::economyai */

#endif
