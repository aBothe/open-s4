/*
 * EcoCandidateSearch.hpp - the candidate helpers of the planner of EconomyAI.dll (image base 0x19800000). The class and the
 * member names are guesses; the class has no state. The originals are thiscall members of the node registry (0x1980A1E0,
 * 0x1980A750) and of the sector storage (0x1980E240, 0x1980E030); here the object is the first parameter.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCANDIDATESEARCH_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCANDIDATESEARCH_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoCandidateArea.hpp"
#include "engine/economyai/planning/EcoCandidateNodeEntry.hpp"
#include "game/ecosector/IAIEcoManager.hpp"

namespace engine::economyai {

class EcoNodeRegistry;
class EcoSectorStorage;

class EcoCandidateSearch {
public:
    /* 0x1980A1E0 (thiscall on the registry, two arguments: key, buffer; ret 8; returns al): appends to the buffer each node of
     * the registry whose field2C is the key, a decimal prefix of it or the other way round, and follows the related children.
     * True at once for a top-level node with the key itself; else whether any node was appended. */
    static bool CollectRelatedNodes(const EcoNodeRegistry &registry, int32_t key, EcoCandidateNodeEntry::Buffer &buffer);

    /* 0x1980A750 (thiscall, the object is not used; four arguments: evaluator, code, point, buffer; ret 0x10; returns al): true
     * when no entry of the buffer rejects the point (evaluator slot 10, or a shared block with the entry's position). */
    static bool NoEntryRejectsPoint(const game::ecosector::IAIEcoManager &evaluator, int32_t code, int32_t point,
                                    EcoCandidateNodeEntry::Buffer &buffer);

    /* 0x1980E240 (thiscall on the storage, eight arguments; ret 0x20; returns al): scores about twenty points of the area that
     * pass NoEntryRejectsPoint and gives the best score and its index; true when a score above 0 was found. For code 5,
     * pointC is replaced by the evaluator's slot 65 for the area. */
    static bool FindBestPoint(EcoSectorStorage &storage, int32_t code, const EcoCandidateArea *area,
                              EcoCandidateNodeEntry::Buffer &buffer, int32_t *bestScore, int32_t *bestIndex, int32_t pointB,
                              int32_t pointC, int32_t flagWord);

    /* 0x1980E030 (thiscall on the storage, no arguments; ret 0; returns al): when the evaluator's slot 72 minus slot 71 is
     * large enough, takes the first object of kind 0x2A (above 40) or 0x29 (above 15) that slot 19 accepts and passes it to
     * slot 26; true when it did. */
    static bool ReleaseSurplusObject(EcoSectorStorage &storage);
};

/* hook thunks: the original calling convention and ret N of each entry (EcoCandidateSearch.cpp) */
bool CC_THISCALL S4R_EcoCandidateSearch_CollectRelatedNodes(EcoNodeRegistry *registry, int32_t key,
                                                            EcoCandidateNodeEntry::Buffer *buffer);
bool CC_THISCALL S4R_EcoCandidateSearch_NoEntryRejectsPoint(void *self, game::ecosector::IAIEcoManager *evaluator, int32_t code,
                                                            int32_t point, EcoCandidateNodeEntry::Buffer *buffer);
bool CC_THISCALL S4R_EcoCandidateSearch_FindBestPoint(EcoSectorStorage *storage, int32_t code, const EcoCandidateArea *area,
                                                      EcoCandidateNodeEntry::Buffer *buffer, int32_t *bestScore,
                                                      int32_t *bestIndex, int32_t pointB, int32_t pointC, int32_t flagWord);
bool CC_THISCALL S4R_EcoCandidateSearch_ReleaseSurplusObject(EcoSectorStorage *storage);

} /* namespace engine::economyai */

#endif
