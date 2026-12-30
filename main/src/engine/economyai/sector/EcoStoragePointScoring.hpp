/*
 * EcoStoragePointScoring.hpp - the point scoring of EconomyAI.dll: 0x1980EAC0 scores one point for a code, 0x1980E8B0
 * keeps the records with a positive score, and 0x198141B0 releases the vector of one such record. The first two are
 * thiscall with the EcoSectorStorage as this; they are static members here, apart from EcoSectorStorage. The class name
 * and the function names are guesses.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSTORAGEPOINTSCORING_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSTORAGEPOINTSCORING_HPP

#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/records/EcoRecord.hpp"

namespace engine::economyai {

class EcoSectorStorage;

class EcoStoragePointScoring {
public:
    /* 0x1980E8B0 (thiscall, six arguments, ret 0x18; returns eax): empties the output and appends every source record
     * whose score is above 0. Returns the size of the output. The third and sixth arguments are not read. */
    static int32_t CollectScoredRecords(EcoSectorStorage &storage, int32_t code, const EcoRecord *sources, int32_t unused,
                                        msvc6::Vector<EcoRecord> *output, int32_t count, int32_t unusedLast);

    /* 0x1980EAC0 (thiscall, four arguments: code, packed point, unused, scale; ret 0x10; returns eax) */
    static int32_t ScorePoint(EcoSectorStorage &storage, int32_t code, int32_t packedPoint, int32_t unused, int32_t scale);

    /* 0x198141B0 (thiscall on the vector at +0x3C of an EcoRecord, no arguments; ret 0; eax 0): frees the block and zeroes
     * the three pointers */
    static int32_t ReleaseEntries(msvc6::Vector<EcoIndexPair> &entries);
};

/* hook thunks: the original calling convention and ret N */
int32_t CC_THISCALL S4R_EcoStoragePointScoring_CollectScoredRecords(EcoSectorStorage *self, int32_t code,
                                                                    const EcoRecord *sources, int32_t unused,
                                                                    msvc6::Vector<EcoRecord> *output, int32_t count,
                                                                    int32_t unusedLast);
int32_t CC_THISCALL S4R_EcoStoragePointScoring_ScorePoint(EcoSectorStorage *self, int32_t code, int32_t packedPoint,
                                                          int32_t unused, int32_t scale);
int32_t CC_THISCALL S4R_EcoStoragePointScoring_ReleaseEntries(msvc6::Vector<EcoIndexPair> *self);

} /* namespace engine::economyai */

#endif
