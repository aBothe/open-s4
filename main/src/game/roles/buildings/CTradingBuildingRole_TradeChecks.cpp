/* game/roles/buildings/CTradingBuildingRole_TradeChecks.cpp - two functions of CTradingBuildingRole that test an object against the
   building of primaryTargetId (0x43E930, AcceptsTradeObject) and set the kind and the state of the trade piles of one id (0x43C4A0,
   SetPileKindAndStateById). The names are guesses. */
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/tasks/ObjectTaskArm.hpp"

namespace {

/* the object of an id when it is of kind 8 (a building), else null */
game::simulation::ObjectBase *BuildingOfId(uint32_t id)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || static_cast<uint8_t>(object->kind) != 8)
        return nullptr;
    return object;
}

} // namespace

/* 0x43E930 (thiscall, one argument: an object; ret 4; returns al). The building of primaryTargetId (kind 8; bug of the original fixed: a
   missing one answers false, the original read its type) and the object are compared by their types (+0x0C):
   both 0x20: BlockShipActive(object) decides; else when either is 0x21: CellHoldsDonkey(object), or else HasPendingOrCellIdFour
   (ecx is this for both). Otherwise false. */
bool game::roles::buildings::CTradingBuildingRole::AcceptsTradeObject(game::simulation::ObjectBase *object)
{
    if (primaryTargetId == 0)
        return false;
    game::simulation::ObjectBase *const building = BuildingOfId(primaryTargetId);
    if (building == nullptr)
        return false;
    const uint16_t buildingType = building->type;
    const uint16_t objectType = object->type;
    if (buildingType == 0x20 && objectType == 0x20)
        return BlockShipActive(static_cast<game::simulation::CBuilding *>(object));
    if (buildingType == 0x21 || objectType == 0x21) {
        if (CellHoldsDonkey(static_cast<game::simulation::CBuilding *>(object)))
            return true;
        return game::tasks::HasPendingOrCellIdFour(this, object);
    }
    return false;
}

/* 0x43C4A0 (thiscall, two stack arguments: the pile id (dword), the kind byte; ret 8). For each index of the footprint's pile count
   whose pile id equals the argument, the pile's pileKind becomes the byte and its role gets SetState(1); the loop does not stop at the
   first match. eax at the return is the count when the loop ran (the last movsx), else the footprint pointer (the value it had before
   the count test). No caller in the exe is a direct call (the function is reached through a slot); the value is kept as the original
   leaves it. */
uint32_t game::roles::buildings::CTradingBuildingRole::SetPileKindAndStateById(uint32_t pileId, uint8_t pileKind)
{
    const int32_t count = static_cast<int32_t>(footprint->tradePileCount);
    if (count <= 0)
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(footprint));
    for (int32_t index = 0; index < count; ++index) {
        if (static_cast<uint32_t>(pileIds[index]) != pileId)
            continue;
        /* only a pile (kind 0x10) is taken. Bug of the original fixed: it read the role of a missing one */
        game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[pileIds[index]];
        const bool isPile = object != nullptr && static_cast<uint8_t>(object->kind) == 0x10;
        if (!isPile)
            continue;
        game::simulation::CPile *const pile = static_cast<game::simulation::CPile *>(object);
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        pile->pileKind = pileKind;
        role->SetState(1);
    }
    return static_cast<uint32_t>(count);
}

/* 0x43E930 (thiscall, one argument: an object; ret 4; returns al) */
uint8_t CC_THISCALL S4R_CTradingBuildingRole_AcceptsTradeObject(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *object)
{
    const bool result = self->AcceptsTradeObject(object);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result ? 1 : 0;
}

/* 0x43C4A0 (thiscall, two stack arguments; ret 8; returns eax as the original leaves it) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SetPileKindAndStateById(game::roles::buildings::CTradingBuildingRole *self, uint32_t pileId, uint32_t pileKind)
{
    const uint32_t result = self->SetPileKindAndStateById(pileId, static_cast<uint8_t>(pileKind));
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}
