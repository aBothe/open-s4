/**
 * @file CEcoSector_ServeKindQueues.cpp
 * @brief CEcoSector (the eco sector, RTTI)
 * @details
 *   `src/game/ecosector/CEcoSector_ServeKindQueues.cpp` (with `CEcoSector.hpp`)
 *   `CEcoSector::ServeKindQueues` (0x49CD00): the per-entry helper of the table at +0x18 (SectorTables.cpp, 0x4A0920).
 */

/* game/ecosector/CEcoSector_ServeKindQueues.cpp - CEcoSector::ServeKindQueues (0x49CD00; thiscall, no arguments; ret 0).
   The member name is by its use (a guess from the listing): the function serves the queues of the kinds in the order of
   their transport priority. Rank 1 up to 0x2A: the kind whose priority word (transportPriority.priority[kind]) equals the
   rank is served; the search starts at kind 1, or at kind 10 when kind 10 is in its second pass.
   Per served kind (its queue, a msvc6::DequeRecord<uint16_t> at kindQueues + 0x30 * kind, must hold elements):
     1. V pass: the buildings that take this good (supplyPriority.BuildingsSuppliedWith, 8-byte entries) get a value
        ((buildingEntryCounts[building] << 8) + 0x80) / priority (signed), -1 for priority 0. The lowest value (not -1) whose building
        has a queue element (flag 0x1000 "Working" and type == building, or any building for 0x54) gives the best building.
     2. Candidates: the queue elements are read from the front; an element whose object is null or not a building kind
        leaves the whole function at once. An element is taken when the rules of the listing accept it (see below).
     3. The queue is then shortened: for kind 10 in its first pass one element leaves the back; otherwise all elements go.
     4. Scoring: each candidate asks its role (slot 14, kind) for a target building; the nearest pile of the link of the kind
        (CEcoSector::NearestPileInChain) gives the score (room << 16) / hex distance, or 0x10000 when the candidate is
        under construction (flag 0x01000000); a pile of 0 gives score 0.
     5. Selection: the best score whose pile differs from the role's slot 16 result is taken; its target gets a pile
        (slot 10 of the pile + its byte +0x47 must be below 8); ProduceEntry(pile, target) then counts buildingEntryCounts[best building].
   Kind 10 runs twice per rank (the flag at the stack offset 0x13): the first pass shortens the queue by one element and the
   rank is served again in the second pass, which clears the queue. The cleanup at the end of the second pass (0x49D420)
   pops every element of the queue from the back; scoring and ProduceEntry can have pushed elements again, so it runs.
   The original frame is not zeroed: scores, piles and the building vector are read where the listing reads them before
   they were written in this call. They are zeroed on entry here (the arrays persist across kinds, as in the frame).
   Read to the last ret (0x49D974). */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/supply/BuildingSupplyPriority.hpp"
#include "game/ai/darktribe/CAIShaman.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6_deque.h"
#include "msvc6_runtime.hpp"
#include "UnwindGuard.hpp"

namespace game::ecosector {

void CEcoSector::ServeKindQueues()
{
    using game::simulation::CObjectList;
    using game::simulation::ObjectBase;
    using game::simulation::ObjectFlags;
    using SlotIntFn = uint32_t (CC_THISCALL *)(void *, uint32_t);
    using Queue = msvc6::DequeRecord<uint16_t>;

    constexpr int kKindCount = 0x2B;        /* the kinds 0 to 0x2A; kind 0 is never served */
    constexpr int kKindTen = 10;
    constexpr int kCandidateLimit = 100;    /* the candidate list holds 100 ids (the loop stops there) */
    constexpr int kBuildingCapacity = 0x53; /* buildings kinds 0x00 to 0x52 */
    constexpr int kWordSlotCount = 0x2A;    /* buildingEntryCounts has 0x2A words; the count of a building is checked against it */
    constexpr int kAnyBuildingKind = 0x54;  /* the building id that accepts any building of the queue */

    /* one element leaves the back of a queue (the pop of the listing at 0x49D1B0-0x49D225 and 0x49D742-0x49D8F4) */
    const auto popBackElement = [](Queue *queue) {
        if (queue->end.cur == queue->end.blockFirst)
            queue->PopBack();
        queue->end.cur -= 1;
        queue->count -= 1;
        if (queue->count == 0)
            queue->PopBack();
    };

    /* the queue record of a kind: kindQueues + 0x30 * kind */
    const auto queueOf = [this](int queueKind) {
        return reinterpret_cast<Queue *>(static_cast<uintptr_t>(kindQueues.begin) + static_cast<uintptr_t>(queueKind) * 0x30u);
    };

    /* the frame arrays of the original: kept across the kinds of one call */
    game::ecosector::supply::BuildingSupplyPriority buildings[kBuildingCapacity] = {};
    int32_t scores[kCandidateLimit] = {};
    uint32_t piles[kCandidateLimit] = {};

    int rank = 1;
    int kind = 0;
    bool kindTenSecondPass = false; /* the flag at the stack offset 0x13: kind 10 has had its first pass for this rank */

    while (rank < kKindCount) {
        /* the stack offset 0x1F: set when the building vector is in use for this kind (the buildings count is not zero) */
        bool hasBuildings = false;

        /* the kind of this pass: the second pass of kind 10 keeps kind 10, every other pass searches from kind 1 */
        if (!(kind == kKindTen && kindTenSecondPass))
            kind = 1;
        for (; kind < kKindCount; ++kind) {
            if (static_cast<int>(transportPriority.priority[kind]) == rank)
                break;
        }

        if (kind < kKindCount) {
            Queue *const queue = queueOf(kind);

            if (queue->count != 0) {
                const int buildingCount =
                    supplyPriority.BuildingsSuppliedWith(static_cast<game::GoodKind>(kind), buildings);
                int bestBuilding = -1; /* the best building (-1 none) */
                int lastBuilding = -1; /* the building of the last match */

                /* 1. V pass */
                if (buildingCount > 0) {
                    hasBuildings = true;
                    uint32_t bestValue = 0xFFFFFFFFu; /* the lowest value so far (unsigned compare) */
                    int32_t *values = static_cast<int32_t *>(msvc6::OperatorNew(static_cast<uint32_t>(buildingCount) * 4u));
                    msvc6::UnwindGuard freeValues([&values] { msvc6::OperatorDelete(values); });

                    for (int index = 0; index < buildingCount; ++index) {
                        const game::ecosector::supply::BuildingSupplyPriority &entry = buildings[index];
                        const int building = static_cast<int>(entry.building);
                        values[index] = -1;
                        if (entry.priority != 0) {
                            /* buildingEntryCounts is indexed by the building id as the listing does (the array has 0x2A words) */
                            const int32_t numerator =
                                static_cast<int32_t>((static_cast<uint32_t>(buildingEntryCounts[building]) << 8) + 0x80u);
                            values[index] = numerator / entry.priority;
                        }
                        const uint32_t value = static_cast<uint32_t>(values[index]);
                        if (value >= bestValue || values[index] == -1)
                            continue;

                        /* does an element of the queue take this building? (flag 0x1000 and type, or any for 0x54) */
                        bool matched = false;
                        msvc6::DequeIterator<uint16_t> element = queue->begin;
                        while (element.cur != queue->end.cur) {
                            ObjectBase *object = CObjectList::Instance()[*element.cur];
                            if (object->HasFlag(ObjectFlags::Working)
                                && (building == kAnyBuildingKind || static_cast<int>(object->type) == building)) {
                                matched = true;
                                break;
                            }
                            element.Increment();
                        }
                        if (matched) {
                            lastBuilding = building;
                            bestBuilding = building;
                            bestValue = value;
                        }
                    }
                    freeValues.Dismiss();
                    msvc6::OperatorDelete(values);
                }

                /* 2. candidates: the elements of the queue that the rules accept, at most kCandidateLimit */
                uint32_t candidates[kCandidateLimit] = {};
                int candidateCount = 0;
                msvc6::DequeIterator<uint16_t> element = queue->begin;
                while (element.cur != queue->end.cur) {
                    if (candidateCount == kCandidateLimit)
                        break;
                    const uint32_t id = *element.cur;
                    ObjectBase *object = CObjectList::Instance()[id];
                    if (object == nullptr)
                        return; /* the original leaves the function here */
                    if (static_cast<int>(object->kind) != static_cast<int>(game::simulation::ObjectKind::Building))
                        return; /* the original leaves the function here */

                    const bool working = object->HasFlag(ObjectFlags::Working);
                    const int type = static_cast<int>(object->type);
                    bool accept = false;
                    if (bestBuilding == -1 && !hasBuildings)
                        accept = true;
                    else if (type == static_cast<int>(game::BuildingKind::Marketplace) && working)
                        accept = true;
                    else if (type == static_cast<int>(game::BuildingKind::Port) && working)
                        accept = true;
                    else if (bestBuilding == kAnyBuildingKind && working)
                        accept = true;
                    else
                        accept = (type == bestBuilding && working);
                    if (accept)
                        candidates[candidateCount++] = id;
                    element.Increment();
                }

                /* 3. shorten the queue: kind 10 in its first pass loses one element at the back, otherwise all go */
                if (kind == kKindTen && !kindTenSecondPass) {
                    popBackElement(queue);
                } else {
                    msvc6::DequeIterator<uint16_t> discarded;
                    queue->Erase(&discarded, queue->begin, queue->end);
                }

                /* 4. scoring and 5. selection */
                if (candidateCount != 0) {
                    for (int index = 0; index < candidateCount; ++index) {
                        const uint32_t candidate = candidates[index];
                        if (candidate == 0) {
                            scores[index] = 0;
                            continue;
                        }
                        ObjectBase *candidateObject = CObjectList::Instance()[candidate];
                        void *const role = *reinterpret_cast<void **>(reinterpret_cast<char *>(candidateObject) + 0x58);
                        const uint32_t targetId = reinterpret_cast<SlotIntFn>(VFUNC(role, 14))(role, static_cast<uint32_t>(kind));
                        if (targetId == 0)
                            continue; /* the score and the pile of this index keep their values */

                        ObjectBase *targetObject = CObjectList::Instance()[targetId];
                        const uint32_t link = S4R_AINode_KindLink(this, static_cast<uint32_t>(kind));
                        const uint32_t pile = NearestPileInChain(link, candidateObject->pos.X(), candidateObject->pos.Y());
                        if (pile == 0) {
                            scores[index] = 0;
                            continue;
                        }
                        ObjectBase *pileObject = CObjectList::Instance()[pile];
                        const int distance = game::map::HexDistance(candidateObject->pos.X() - pileObject->pos.X(),
                                                                    candidateObject->pos.Y() - pileObject->pos.Y());
                        piles[index] = pile;
                        if (!candidateObject->HasFlag(ObjectFlags::UnderConstruction)) {
                            const int32_t roomScore = reinterpret_cast<game::simulation::CPile *>(targetObject)->RoomScore();
                            const int32_t shifted = static_cast<int32_t>(static_cast<uint32_t>(roomScore) << 16);
                            scores[index] = shifted / distance;
                        } else {
                            scores[index] = 0x10000;
                        }
                    }

                    /* 5. the best score (unsigned, starting at 0) whose pile differs from the role's slot 16 result */
                    int32_t bestScore = 0;
                    uint32_t bestCandidate = 0;
                    uint32_t bestPile = 0;
                    for (int index = 0; index < candidateCount; ++index) {
                        if (static_cast<uint32_t>(scores[index]) <= static_cast<uint32_t>(bestScore))
                            continue;
                        const uint32_t candidate = candidates[index];
                        const uint32_t pile = piles[index];
                        ObjectBase *candidateObject = CObjectList::Instance()[candidate];
                        void *const role = *reinterpret_cast<void **>(reinterpret_cast<char *>(candidateObject) + 0x58);
                        const uint32_t slot16 = reinterpret_cast<SlotIntFn>(VFUNC(role, 16))(role, static_cast<uint32_t>(kind));
                        if (slot16 != pile) {
                            bestScore = scores[index];
                            bestCandidate = candidate;
                            bestPile = pile;
                        }
                    }

                    if (bestScore != 0) {
                        ObjectBase *bestObject = CObjectList::Instance()[bestCandidate];
                        void *const role = *reinterpret_cast<void **>(reinterpret_cast<char *>(bestObject) + 0x58);
                        const uint32_t target = reinterpret_cast<SlotIntFn>(VFUNC(role, 16))(role, static_cast<uint32_t>(kind));
                        ObjectBase *targetObject = CObjectList::Instance()[target];
                        /* the original reads byte +0x47 before it calls slot 10 */
                        const int32_t pileBytes = static_cast<int32_t>(reinterpret_cast<game::simulation::CPile *>(targetObject)->reservedRoomCount);
                        const int32_t slot10 = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(static_cast<void *>(targetObject), 10))(targetObject);
                        if (slot10 + pileBytes < 8 && target != 0) {
                            if (ProduceEntry(bestPile, target)) {
                                /* buildingEntryCounts counts the entries of the building (only the 0x2A first kinds are counted) */
                                if (lastBuilding >= 0 && lastBuilding < kWordSlotCount)
                                    buildingEntryCounts[lastBuilding] += 1;
                            }
                        }
                    }
                }
            }
        }

        /* end of the kind (0x49D403): kind 10 runs its second pass at the same rank */
        if (kind == kKindTen) {
            if (!kindTenSecondPass) {
                kindTenSecondPass = true;
                continue;
            }
            /* the second pass of kind 10 (0x49D420): the queue is cleared from the back. The erase of step 3 emptied it,
               and scoring and ProduceEntry may have pushed elements again; the count of the elements is the distance
               from begin to end, which is what the listing pops. The copy part of that block moves zero elements here. */
            Queue *const queueTen = queueOf(kKindTen);
            const int remaining = Queue::Distance(queueTen->begin, queueTen->end);
            for (int popped = 0; popped < remaining; ++popped)
                popBackElement(queueTen);
        }
        kindTenSecondPass = false;
        ++rank;
    }
}

} // namespace game::ecosector

/* the hook entry (thiscall, no arguments; ret 0) of 0x49CD00 */
void CC_THISCALL S4R_CEcoSector_ServeKindQueues(game::ecosector::CEcoSector *self)
{
    self->ServeKindQueues();
    S4R_NO_TAIL_JUMP();
}
