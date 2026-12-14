/**
 * @file CAnimalManager_Remove.cpp
 * @brief CAnimalManager::Remove (0x415970, an animal leaves the manager: the counts that PlaceAnimal raised go down, then CMapObjectMgr::Kill 0x476070 (boundary, the object system)), and CLandAnimal's virtual slot 9 (0x419240, `RemoveFromManager`: removes the animal by its id at +8)
 * @details
 *   Checked: `checkrets.py` 0 mismatches of 863 hooks; Romans 1 and ao_maya1 seed traces identical with both hooks left out (6 of 6 lines each). Reached in the hunt test map (`tools/test/maps/0-hunt-test.map`, a fast start of 75 s): one removal (animal id 231) through the land animal's slot 9 (0x41924C is its caller), counted with temporary logs (removed again). The other callers (0x413919, 0x4185F7, 0x41877E) were not reached.
 */

/*
 * game/animals/CAnimalManager_Remove.cpp - CAnimalManager::Remove (0x415970): an animal leaves the manager (its object id
 * is the argument). The counts that PlaceAnimal raises go down again, then the object is killed (CMapObjectMgr::Kill,
 * 0x476070, not rebuilt: the object system's function).
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game {
namespace animals {


#define REMOVE_KIND_RECORDS ((uint8_t *)0x0068C9A4)     /* the kinds: 0x28-byte records (count at +0x10, limit at +0x18) */
#define OBJECT_MANAGER      GAME_VAR(void *, 0x00A32A2C) /* CMapObjectMgr (its Kill is 0x476070) */

/* 0x415970 (thiscall, one argument: the object id). An id of 0 does nothing. The kind's record (the kind of the object
   at +0x0C) gives the non-huntable counts: a kind that is not huntable (KindFlag 0) lowers the non-huntable count, and
   when its count (+0x10) is not negative its limit (+0x18) goes down too. */
void CAnimalManager::Remove(int id)
{
    if (id == 0)
        return;
    animalCount = animalCount - 1;
    game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
    int kind = obj->word0C;
    if (KindFlag(kind) == 0) {
        nonHuntCount = nonHuntCount - 1;
        uint8_t *k = REMOVE_KIND_RECORDS + kind * 40;
        if (*(int *)(k + 0x10) >= 0)
            *(int *)(k + 0x18) = *(int *)(k + 0x18) - 1;
    }
    ((void (CC_THISCALL *)(void *, int, int))0x00476070)(OBJECT_MANAGER, id, 0);
}

}
}

/* the hook entry (thiscall) */
void CC_THISCALL S4R_CAnimalManager_Remove(game::animals::CAnimalManager *self, int id) { self->Remove(id); }
