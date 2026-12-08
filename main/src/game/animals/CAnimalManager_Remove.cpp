/*
 * game/animals/CAnimalManager_Remove.cpp - CAnimalManager::Remove (0x415970): an animal leaves the manager (its object id
 * is the argument). The counts that PlaceAnimal raises go down again, then the object is killed (CMapObjectMgr::Kill,
 * 0x476070, not rebuilt: the object system's function).
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalKind.hpp"

namespace game {
namespace animals {

#define REMOVE_OBJECT_TABLE ((uint8_t **)0x00738A4C)    /* the object pointers by id (the shared object table) */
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
    uint8_t *obj = REMOVE_OBJECT_TABLE[id];
    int kind = *(uint16_t *)(obj + 0x0C);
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
