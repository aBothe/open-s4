/*
 * EcoPlannerDecision.hpp - virtual slot 3 (0x198115A0, 0x1AEC bytes and a jump table) of the sector planner of EconomyAI.dll (vtable
 * 0x19816298, image base 0x19800000): for a request of kind 3, 4, 5, 6, 8, 9 or 10 it looks for places, numbers new nodes in
 * the registry and returns a new list of key nodes. An object of this class is the stack frame of one call: the members are
 * the original's locals that live across calls. The class, member and method names are guesses; the kinds have no known names.
 *
 * Not reproduced: the exception frame (its state numbers are dropped, so a throw from a callee runs no cleanup) and the
 * constructors and destructors of the node buffer's elements (0x1980A8C0 and 0x1980A930), whose stores into the frame are
 * overwritten by the zero fill that follows and are not read after the end.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPLANNERDECISION_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPLANNERDECISION_HPP

#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/planning/EcoCandidateNodeEntry.hpp"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoRecord.hpp"
#include "engine/economyai/sector/EcoCellEntryVector.hpp"
#include "engine/economyai/sector/EcoPackedCellVector.hpp"

namespace engine::economyai {

class EcoNodeIndexView;
class EcoNodeRegistry;
class EcoNumberedNodeRegistry;
class EcoOwningListNode;
class EcoSectorPlanner;
class EcoSectorStorage;
struct EcoNode;

class EcoPlannerDecision {
public:
    /* 0x198115A0 (thiscall on the planner, two arguments: kind, request; ret 8; returns eax): the new result list, or null
     * for a kind without a case (7 and everything outside 3..10) and where a case ends before it allocates its list. */
    static EcoOwningListNode *Decide(EcoSectorPlanner &planner, int32_t kind, const EcoPlanRequest *request);

private:
    /* the point block that the evaluator's slot 7 takes (four dwords; the names are guesses) */
    struct SearchCentre {
        int32_t x;
        int32_t y;
        int32_t id;
        int32_t radius; /* always 0x10 */
    };

    static constexpr int32_t kNodeEntryCount = 0x3C;
    static constexpr int32_t kSlotRecordCount = 0x50;
    static constexpr uint32_t kNodeBufferBytes = kNodeEntryCount * sizeof(EcoCandidateNodeEntry);
    /* the capacity of a score list */
    static constexpr uint32_t kScoreListCapacity = 5;
    static constexpr int32_t kSearchRadius = 0x10;

    EcoPlannerDecision(EcoSectorPlanner &plannerObject, const EcoPlanRequest *requestObject);

    /* the common end of every path: releases the frame's vectors and arrays in the original's order */
    void Release();

    void DecideKind3();
    void DecideKind3NewNodes(int32_t product);
    void DecideKind4();
    void DecideKind5();
    void DecideKind6();
    void DecideKind8();
    void DecideKind9();
    void DecideKind10();

    /* the planner's object pointers, read again at every use as in the original */
    EcoSectorStorage *Storage() const;
    EcoNodeRegistry *StorageRegistry() const;
    EcoNodeRegistry *ValueTwoRegistry() const;
    EcoNodeIndexView *ValueTwoIndexView() const;
    EcoNumberedNodeRegistry *ValueTwoNumberedRegistry() const;

    EcoCandidateNodeEntry::Buffer &NodeBuffer();
    EcoRecord *SlotRecords(); /* the fixed array of 0x50 records that the evaluator's slot 66 fills */

    /* FindKindCNodeByField2C on the storage, then true when the node exists and its field30 is 0 */
    bool HasUnusedKindCNode(int32_t product) const;
    /* the production row of (childResult, product): its word at +0x08 divided by 16, plus 1 */
    int32_t SearchCount(int32_t product) const;
    /* the evaluator's slot 7 with the candidate vector; returns its count */
    int32_t CollectCandidates(int32_t product, const SearchCentre &centre, int32_t count);
    /* a new EcoOwningListNode (null when the allocation fails) */
    static EcoOwningListNode *NewList();
    /* a new EcoAllocatedRecord of capacity 5 (null when the allocation fails) */
    static EcoAllocatedRecord *NewScoreList();
    /* a new EcoKeyNode appended to list (null is appended when the allocation fails) */
    static void AppendKeyNode(EcoOwningListNode *list, int32_t keyWordA, int32_t keyWordB, int32_t keyWordC, int32_t keyWordD);
    /* a new EcoLinkedRecord of the area, inserted by score into scores */
    void InsertCandidate(EcoAllocatedRecord *scores, const EcoRecord *area, int32_t tableIndex, int32_t fourthValue,
                         int32_t score);
    /* adds the node of one score list entry to the numbered registry and returns its number */
    int32_t AddNumberedCandidate(const EcoListNode *entry, int32_t parentNumber);
    /* the scalar deleting destructor of a score list, when there is one */
    static void DeleteScoreList(EcoAllocatedRecord *scores);
    /* releases the pair vector of each record of the vector, then empties the vector */
    static void EraseRecords(msvc6::Vector<EcoRecord> &records);

    EcoSectorPlanner &planner;
    const EcoPlanRequest *request;
    EcoOwningListNode *resultList;

    msvc6::Vector<EcoRecord> scoredRecords;    /* the records taken from the slot records (kind 3) */
    EcoCellEntryVector cells;                  /* 16-byte entries (kind 4) */
    msvc6::Vector<EcoRecord> candidates;       /* what the evaluator's slots 7 and 8 fill */
    EcoPackedCellVector windowCells;           /* dwords (kind 10) */

    alignas(4) uint8_t nodeBufferBytes[kNodeBufferBytes];
    alignas(4) uint8_t slotRecordBytes[kSlotRecordCount * sizeof(EcoRecord)];
};

/* hook thunk of 0x198115A0 (thiscall, ret 8) */
EcoOwningListNode *CC_THISCALL S4R_EcoPlannerDecision_Decide(EcoSectorPlanner *self, int32_t kind, const EcoPlanRequest *request);

} /* namespace engine::economyai */

#endif
