/*
 * EcoCandidateSearch.cpp - 0x1980A1E0, 0x1980A750, 0x1980E240 and 0x1980E030 of EconomyAI.dll. The exception frame of
 * 0x1980E030 (cleanup of its local vector only) is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoCandidateSearch.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoGridArithmetic.hpp"
#include "engine/economyai/support/EcoIdPrefixRelation.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the child list of a node: its field30 read as the EcoNodeList pointer */
EcoNodeList *ChildListOf(const EcoNode *node)
{
    return reinterpret_cast<EcoNodeList *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->field30)));
}

EcoNode *NodeAt(const EcoNodeList *list, int32_t index)
{
    return reinterpret_cast<EcoNode *>(list->FindByIndex(index));
}

/* the order of the stores is the listing's */
void StoreNode(EcoCandidateNodeEntry &entry, const EcoNode *node)
{
    entry.field18 = node->field18;
    entry.kind = node->kind;
    entry.stateFlag = node->stateFlag;
    entry.id = node->id;
    entry.linkedId = node->linkedId;
}

} /* namespace */

/* 0x1980A1E0 (thiscall on the registry; ret 8; returns al). */
bool EcoCandidateSearch::CollectRelatedNodes(const EcoNodeRegistry &registry, int32_t key, EcoCandidateNodeEntry::Buffer &buffer)
{
    EcoCandidateNodeEntry *const entries = buffer.entries;
    int32_t entryCount = 0;
    while (entries[entryCount].id != 0)
        ++entryCount;

    /* bug of the original kept: the child index is not reset for the next top-level node, only when the walk goes down */
    int32_t childIndex = 0;
    bool found = false;
    for (int32_t nodeIndex = 0; nodeIndex < registry.nodes->count; ++nodeIndex) {
        const EcoNode *node = NodeAt(registry.nodes, nodeIndex);
        if (!EcoIdPrefixRelation::IsEqualOrDecimalPrefix(node->field2C, key))
            continue;
        found = true;
        StoreNode(entries[entryCount++], node);
        if (node->field2C == key)
            return true;
        while (childIndex < ChildListOf(node)->count) {
            const EcoNode *child = NodeAt(ChildListOf(node), childIndex);
            if (EcoIdPrefixRelation::IsEqualOrDecimalPrefix(child->field2C, key)) {
                StoreNode(entries[entryCount++], child);
                found = true;
                if (child->field2C != key) {
                    node = child;
                    childIndex = 0;
                    continue;
                }
            }
            ++childIndex;
        }
    }
    return found;
}

/* 0x1980A750 (thiscall; ret 0x10; returns al). */
bool EcoCandidateSearch::NoEntryRejectsPoint(const game::ecosector::IAIEcoManager &evaluator, int32_t code, int32_t point,
                                             EcoCandidateNodeEntry::Buffer &buffer)
{
    for (const EcoCandidateNodeEntry *entry = buffer.entries; entry->id != 0; ++entry) {
        /* slot 10 is declared non-const */
        if (const_cast<game::ecosector::IAIEcoManager &>(evaluator).Slot10(
                static_cast<uint32_t>(entry->id), static_cast<uint32_t>(entry->linkedId), static_cast<uint32_t>(code),
                static_cast<uint32_t>(point)))
            return false;
        if (entry->blockedPosition != 0 && EcoPositionsShareBlock(point, entry->blockedPosition))
            return false;
    }
    return true;
}

/* 0x1980E240 (thiscall on the storage; ret 0x20; returns al). */
bool EcoCandidateSearch::FindBestPoint(EcoSectorStorage &storage, int32_t code, const EcoCandidateArea *area,
                                       EcoCandidateNodeEntry::Buffer &buffer, int32_t *bestScore, int32_t *bestIndex,
                                       int32_t pointB, int32_t pointC, int32_t flagWord)
{
    int32_t best = 0;
    int32_t index = 0;
    bool found = false;
    const int32_t count = area->pointsBegin == nullptr
                              ? 0
                              : static_cast<int32_t>(reinterpret_cast<const uint8_t *>(area->pointsEnd) -
                                                     reinterpret_cast<const uint8_t *>(area->pointsBegin)) >>
                                    3;
    const int32_t step = count / 20 + 1;
    if (code == 5)
        pointC = static_cast<int32_t>(storage.parent->evaluatorObject->Slot65(area->x, area->y));

    for (int32_t i = 0; i < count; i += step) {
        if (!NoEntryRejectsPoint(*storage.parent->evaluatorObject, code, area->pointsBegin[i].packedPoint, buffer))
            continue;
        const int32_t score = storage.ScoreCodeAtPoints(code, 1, area->pointsBegin[i].packedPoint, pointB, pointC, flagWord,
                                                        area->pointsBegin[i].value);
        if (score > best) {
            best = score;
            index = i;
            found = true;
        }
    }
    *bestScore = best;
    *bestIndex = index;
    return found;
}

/* 0x1980E030 (thiscall on the storage; ret 0; returns al). The listing runs a loop of ten steps of which only the first does
 * anything. The one vector serves both slot 40 calls. */
bool EcoCandidateSearch::ReleaseSurplusObject(EcoSectorStorage &storage)
{
    msvc6::Vector<uint32_t> objects;
    objects.alloc = 0; /* the listing takes this byte from the stack; nothing reads it */
    objects.first = nullptr;
    objects.last = nullptr;
    objects.end = nullptr;

    const int32_t first = static_cast<int32_t>(storage.parent->evaluatorObject->Slot71());
    const int32_t second = static_cast<int32_t>(storage.parent->evaluatorObject->Slot72());
    const int32_t surplus = static_cast<int32_t>(static_cast<uint32_t>(second) - static_cast<uint32_t>(first));

    uint32_t chosen = 0;
    bool taken = false;
    if (surplus > 0x28) {
        storage.parent->evaluatorObject->Slot40(0x2A, &objects);
        if (objects.first != nullptr && (objects.last - objects.first) != 0 &&
            static_cast<uint8_t>(storage.parent->evaluatorObject->Slot19(objects.first[0])) != 0) {
            chosen = objects.first[0];
            taken = true;
        }
    }
    if (!taken && surplus > 0xF) {
        storage.parent->evaluatorObject->Slot40(0x29, &objects);
        if (objects.first != nullptr && (objects.last - objects.first) != 0 &&
            static_cast<uint8_t>(storage.parent->evaluatorObject->Slot19(objects.first[0])) != 0)
            chosen = objects.first[0];
    }

    if (chosen != 0) {
        storage.parent->evaluatorObject->Slot26(chosen);
        EconomyDelete(objects.first);
        return true;
    }
    EconomyDelete(objects.first);
    return false;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoCandidateSearch_CollectRelatedNodes(EcoNodeRegistry *registry, int32_t key,
                                                            EcoCandidateNodeEntry::Buffer *buffer)
{
    const bool result = EcoCandidateSearch::CollectRelatedNodes(*registry, key, *buffer);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoCandidateSearch_NoEntryRejectsPoint(void *self, game::ecosector::IAIEcoManager *evaluator, int32_t code,
                                                            int32_t point, EcoCandidateNodeEntry::Buffer *buffer)
{
    const bool result = EcoCandidateSearch::NoEntryRejectsPoint(*evaluator, code, point, *buffer);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoCandidateSearch_FindBestPoint(EcoSectorStorage *storage, int32_t code, const EcoCandidateArea *area,
                                                      EcoCandidateNodeEntry::Buffer *buffer, int32_t *bestScore,
                                                      int32_t *bestIndex, int32_t pointB, int32_t pointC, int32_t flagWord)
{
    const bool result = EcoCandidateSearch::FindBestPoint(*storage, code, area, *buffer, bestScore, bestIndex, pointB, pointC,
                                                          flagWord);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoCandidateSearch_ReleaseSurplusObject(EcoSectorStorage *storage)
{
    const bool result = EcoCandidateSearch::ReleaseSurplusObject(*storage);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
