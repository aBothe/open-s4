/* game/ecosector/CEcoManager_RecordNearObjects.cpp - CEcoManager::RecordNearObjects (the name is a guess), vtable slot 6 of
   CEcoManager: 0x4F7F20 (stdcall, seven stack arguments: the object, out, targetLevel, player, id1, id2, id3; ret 0x1C; returns
   out in eax). An id of -1 is absent. Each present object is asked for its position through slot 13 (a virtual call on the object);
   when one of them gives no position, out gets the empty record. The cells (x >> 4, y >> 4) of the present objects are averaged
   (signed, divided by the number of present ids) and the player's pointer list is searched there with LookupInRange (kind 0x10,
   radius 1). A found node is copied into result (CopyReusingItems); when targetLevel is not 0x10, slot 66 of the object fills temp
   from result (the query reads result as a LevelQuery) and temp is assigned back to result (not field3C). out gets a copy of result.
   The SEH frame of the original is reduced to two UnwindGuards: the items of result and of temp (the state numbers are not
   reproduced). temp is value-initialised to zero before InitEmpty; the original leaves its other bytes as stack garbage, which
   only shows when slot 66 writes nothing to temp (then the zeros are copied into result). */
#include "game/ecosector/CEcoManager.hpp"
#include "game/ecosector/CEcoRecord.hpp"
#include "UnwindGuard.hpp"

namespace game::ecosector {

namespace {

/* the level the list is searched at: the LookupInRange kind, the level word stored in result, and the target that skips the query */
constexpr uint32_t kSearchLevel = 0x10;
/* the radius of the search around the average cell */
constexpr int32_t kSearchRadius = 1;
/* an id argument of -1 means that there is no object */
constexpr uint32_t kAbsentId = 0xFFFFFFFFu;

/* slot 13 of CEcoManager: the object's position of an id (stdcall; returns al) */
using ObjectPositionFn = uint8_t(CC_STDCALL *)(void *unusedArgument, uint32_t id, uint32_t *x, int32_t *y);
/* slot 66 of CEcoManager: the level query (stdcall, five stack arguments) */
using LevelQueryFn = uint32_t(CC_STDCALL *)(void *object, uint32_t player, uint32_t targetLevel, const CEcoManager::LevelQuery *query, CEcoRecord *out);

} /* namespace */

/* 0x4F7F20 (stdcall, seven stack arguments, ret 0x1C; returns out): see the file header. */
CEcoRecord *CEcoManager::RecordNearObjects(void *object, CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3)
{
    const uint32_t ids[3] = {id1, id2, id3};

    /* the record that the copy into out is made from; the items are freed on every exit */
    CEcoRecord result{};
    msvc6::UnwindGuard destroyResult([&result] { result.ClearItems(); });
    /* the array iterator of the original gives one record its constructor (InitEmpty) */
    CEcoRecord temp{};
    temp.InitEmpty();
    msvc6::UnwindGuard destroyTemp([&temp] { temp.ClearItems(); });

    uint32_t presentCount = 0;
    for (uint32_t id : ids) {
        if (id != kAbsentId)
            ++presentCount;
    }

    if (presentCount != 0) {
        /* the original reads the player's list only when an id is present */
        CEcoPointerList *list = PointerListOf(static_cast<CEcoManager *>(object), player);
        if (list == nullptr) {
            out->CopyConstruct(result);
            return out;
        }
        /* positions of the present objects; an absent id keeps 0 and adds nothing to the average */
        int32_t x[3] = {0, 0, 0};
        int32_t y[3] = {0, 0, 0};
        bool allPositionsKnown = true;
        for (uint32_t index = 0; index < 3 && allPositionsKnown; ++index) {
            if (ids[index] == kAbsentId)
                continue;
            const auto objectPosition = reinterpret_cast<ObjectPositionFn>(VFUNC(object, 13));
            allPositionsKnown = objectPosition(object, ids[index], reinterpret_cast<uint32_t *>(&x[index]), &y[index]) != 0;
        }

        if (allPositionsKnown) {
            const int32_t averageX = ((x[0] >> 4) + (x[1] >> 4) + (x[2] >> 4)) / static_cast<int32_t>(presentCount);
            const int32_t averageY = ((y[0] >> 4) + (y[1] >> 4) + (y[2] >> 4)) / static_cast<int32_t>(presentCount);
            const uint32_t foundAddress = list->LookupInRange(static_cast<int32_t>(kSearchLevel), averageX, averageY, kSearchRadius);
            if (foundAddress != 0) {
                /* stored and then overwritten by the copy below: kept as the original stores it */
                result.cellAndLevel[3] = kSearchLevel;
                CEcoRecord::CopyReusingItems(reinterpret_cast<const CEcoRecord *>(static_cast<uintptr_t>(foundAddress)), &result);
                if (targetLevel != kSearchLevel) {
                    const auto levelQuery = reinterpret_cast<LevelQueryFn>(VFUNC(object, 66));
                    levelQuery(object, player, targetLevel, reinterpret_cast<const CEcoManager::LevelQuery *>(&result), &temp);
                    result.Assign(temp);
                }
            }
        }
    }

    out->CopyConstruct(result);
    return out;
}

} /* namespace game::ecosector */

game::ecosector::CEcoRecord *CC_STDCALL S4R_CEcoManager_RecordNearObjects(void *object, game::ecosector::CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3)
{
    return game::ecosector::CEcoManager::RecordNearObjects(object, out, targetLevel, player, id1, id2, id3);
}
