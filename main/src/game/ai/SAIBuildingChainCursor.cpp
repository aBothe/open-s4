/*
 * SAIBuildingChainCursor.cpp - the cursor over one chain of buildings (SAIBuildingChainCursor.hpp).
 *
 * 0x509990 (thiscall, ret 8): Begin. The result of CBuildingLists::FirstObject (0x426020, rebuilt) for the player and the kind
 * goes into the cursor; the original returns the cursor in eax.
 *
 * 0x5099B0 (thiscall, ret 8): Next. The object table entry of the id (CObjectList, 0x738A4C) is kept only when it is a
 * building (the byte at +0x0A is 8); otherwise it is 0. The word at +0x2A of that object becomes the next id (the original
 * writes it before it reads the position), then the position dword at +0x4C is split: the low word goes to *x unsigned, the
 * high word to *y signed. The result is 1 when the id is above 0 and 0 otherwise (nothing written then).
 *
 * Bug of the original kept: when the id has no object, or the object is not a building, the original reads the word at
 * address 0x2A (the object is 0) and the program stops with an access violation. The rebuilt code reads through the null
 * pointer in the same way.
 */
#include "msvc6.h"
#include "game/ai/SAIBuildingChainCursor.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ai {

/* 0x509990 (thiscall, two stack arguments: the player, the kind; ret 8) */
void SAIBuildingChainCursor::Begin(uint32_t player, uint32_t kind)
{
    next = game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(player), static_cast<int>(kind));
}

/* 0x5099B0 (thiscall, two stack arguments: the x and y out pointers; ret 8) */
bool SAIBuildingChainCursor::Next(uint32_t *x, int32_t *y)
{
    if (next <= 0)
        return false;

    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[static_cast<unsigned>(next)];
    const game::simulation::CBuilding *building = nullptr;
    if (object != nullptr && object->kind == game::simulation::ObjectKind::Building)
        building = static_cast<const game::simulation::CBuilding *>(object);

    if (building == nullptr) { /* bug of the original fixed: it read the missing building; the chain ends here */
        next = 0;
        return false;
    }
    next = building->nextInList;

    const uint32_t position = static_cast<uint32_t>(building->point4C);
    *x = position & 0xFFFF;
    *y = static_cast<int32_t>(position) >> 16;
    return true;
}

} /* namespace game::ai */

/* 0x509990 (thiscall, two stack arguments, ret 8): thunk to SAIBuildingChainCursor::Begin; returns the cursor in eax */
game::ai::SAIBuildingChainCursor *CC_THISCALL S4R_SAIBuildingChainCursor_Begin(game::ai::SAIBuildingChainCursor *self, uint32_t player, uint32_t kind)
{
    self->Begin(player, kind);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x5099B0 (thiscall, two stack arguments, ret 8): thunk to SAIBuildingChainCursor::Next */
bool CC_THISCALL S4R_SAIBuildingChainCursor_Next(game::ai::SAIBuildingChainCursor *self, uint32_t *x, int32_t *y)
{
    const bool result = self->Next(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
