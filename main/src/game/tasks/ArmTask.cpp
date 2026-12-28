/**
 * @file ArmTask.cpp
 * @brief game::tasks::ArmTask (0x440920): arms an object with a task
 * @details
 *   ArmTask (0x440920, thiscall, three stack arguments; ret 0xC; bool; a name guess; the owner is not named). It refuses
 *   when KeyPairCount(3, flag) is nonzero or +0x290 is set. It picks the chosen object: the nearest of kinds 2 and 4 by
 *   FindNearestObject, or the pending object, or self. It refuses when the chosen object has +0x138 set or when neither
 *   FindPath (0x518730, rebuilt) finds a path. Then KeyPairAdd(chosen id, 3, flag), and on the chosen object SetObjectIdB,
 *   SetObjectIdA, SetPending138(2) and either the pending branch (SetFlag128(0), NotifyBuildings, SetFlag13D) or the task
 *   branch (position to +0x12C, SetFlag128(1), SetFlag12A(0), the EntityTask {0x5C2524, 0x11, 0xD, 0, target position, 0}
 *   through vtable slot 20, SetFlag13D).
 *   The chosen object is a CCart-layout object (the CCart accessors are called on it, as the original does). The two path
 *   results are not read by the original; each call gets its own 0x58-byte result buffer. The SEH frame of the original is
 *   not reproduced (no destructor calls in the body). The EntityTask vtable is the one the original uses at this site
 *   (0x5C2524; the open 0x5C2224 discrepancy is not resolved here).
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through. Verified by
 *   reading and the gates; the task branch is probably not reached in romans1.
 */
#include "msvc6.h"
#include "game/tasks/ArmTask.hpp"
#include "game/objects/CCart.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/tasks/KeyPairCount.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/map/MapPosition.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/simulation/ObjectFlag13D.hpp"
#include "game/tasks/ObjectTaskArm.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"

using game::simulation::CBuilding;
using game::simulation::CCart;
using game::simulation::CObjectList;
using game::simulation::FindNearestObject;
using game::simulation::ObjectBase;

namespace game::tasks {

namespace {

const uintptr_t kEntityEventVtbl = EXE_ADDRESS(0x005C2524);

}

/* 0x440920 (thiscall, three stack arguments; ret 0xC) */
bool ArmTask(void *self, void *target, void *second, uint8_t flag)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    /* the target is read as a building (its +0x4C point, as CellObjectIdOf reads it), the second object only as an ObjectBase */
    const CBuilding *t = static_cast<const CBuilding *>(target);
    const ObjectBase *s = static_cast<const ObjectBase *>(second);

    if (KeyPairCount(self, 3, flag) != 0)
        return false;
    if (*reinterpret_cast<int32_t *>(o + 0x290) != 0)
        return false;

    const bool pending = HasPendingOrCellIdFour(self, target);
    CCart *chosen = nullptr;
    if (!pending) {
        const int32_t packed = t->point4C;
        const int col = static_cast<int>(static_cast<uint32_t>(packed) & 0xFFFFu);
        const int row = packed >> 16;
        const uint32_t nibble = t->Player();
        chosen = reinterpret_cast<CCart *>(FindNearestObject(4, 5, nibble, col, row));
    } else {
        const uint32_t id = PendingOrCellIdFour(self, target);
        chosen = (id != 0) ? reinterpret_cast<CCart *>(CObjectList::Instance()[id]) : reinterpret_cast<CCart *>(self);
    }
    if (chosen == nullptr)
        return false;
    if (chosen->GetPending138() != 0)
        return false;

    const int32_t posChosen = static_cast<int32_t>(chosen->pos);
    const int32_t posTarget = static_cast<int>(t->pos);
    const int32_t posSecond = static_cast<int>(s->pos);

    uint8_t resultA[0x58];
    uint8_t resultB[0x58];
    const int foundA = game::astar::AStarTiling::FindPath(game::map::MapPosition(posChosen), game::map::MapPosition(posTarget), resultA, 2u);
    const int foundB = game::astar::AStarTiling::FindPath(game::map::MapPosition(posTarget), game::map::MapPosition(posSecond), resultB, 2u);
    if (foundA == 0 && foundB == 0)
        return false;

    const uint16_t chosenId = chosen->id;
    KeyPairAdd(self, chosenId, 3, flag);
    chosen->SetObjectIdB(static_cast<int32_t>(t->id));
    chosen->SetObjectIdA(static_cast<int32_t>(s->id));
    chosen->SetPending138(2);

    if (pending) {
        chosen->SetFlag128(0);
        chosen->NotifyBuildings();
        SetFlag13D(chosen, flag);
        return true;
    }

    chosen->field12C = posChosen;
    chosen->SetFlag128(1);
    chosen->SetFlag12A(0);

    CEntityEvent task{};
    task.vtbl = reinterpret_cast<void *>(kEntityEventVtbl);
    task.event = 0x11;
    task.type = 0x0D;
    task.data0 = 0;
    task.data1 = t->point4C;
    task.data2 = 0;
    void **vtbl = *reinterpret_cast<void ***>(chosen);
    ((void (CC_THISCALL *)(void *, CEntityEvent *))vtbl[20])(chosen, &task);

    SetFlag13D(chosen, flag);
    return true;
}

}

CC_THISCALL bool S4R_ArmTask(void *self, void *target, void *second, unsigned flag)
{
    return game::tasks::ArmTask(self, target, second, static_cast<uint8_t>(flag));
}
