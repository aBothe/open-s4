/* game/CObjectManager.cpp - the object manager's calls of the release path (see CObjectManager.hpp). */
#include "msvc6.h"
#include "game/CObjectManager.hpp"

namespace game::simulation {

#define OBJECT_MANAGER_SLOT  ((void **)0x00A32A2C)   /* the pointer to the manager object (s4.h / ObjectBase.cpp) */

void *CObjectManager::Current()
{
    return *OBJECT_MANAGER_SLOT;
}

/* 0x476070: the original (the boundary), called by its address with the manager in ecx */
void CObjectManager::Update(int id, int value)
{
    ((void (CC_THISCALL *)(void *, int, int))0x00476070)(Current(), id, value);
}

/* 0x455550: the update of the id with value 0 */
void CObjectManager::ReleaseId(int id)
{
    Update(id, 0);
}

}

void CC_THISCALL S4R_CObjectManager_ReleaseId(void *unusedEcx, int id)
{
    (void)unusedEcx;
    game::simulation::CObjectManager::ReleaseId(id);
}
