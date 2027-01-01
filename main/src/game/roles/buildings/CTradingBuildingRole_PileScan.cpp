/* game/roles/buildings/CTradingBuildingRole_PileScan.cpp - scans over the trade piles of CTradingBuildingRole. Each loops over the
   footprint's pile count (a signed byte at footprint +0x39) and the pile id list (pileIds), and passes a pile id on to its object
   of kind 0x10 (CPile). Functions: 0x43C370 (FirstPileIdWithoutState), 0x43E0E0 (SumAmountOfPilesOfKind), 0x43E2E0
   (SumCounterOfPilesOfKind), 0x441B30 (SumAmountOfPilesInState3), 0x441510 (IdOfFirstPileWithStateOneAndStock). The names are guesses.
   Bug of the original fixed: it called a pile id whose object is missing or not a pile through a null pointer; here it is skipped. */
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"

namespace {

/* the object of a pile id when it is of kind 0x10 (a pile), else null */
game::simulation::CPile *PileOfId(uint32_t id)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || static_cast<uint8_t>(object->kind) != 0x10)
        return nullptr;
    return static_cast<game::simulation::CPile *>(object);
}

/* the pile role of a pile (its role at +0x58, read as the trade pile role) */
game::roles::piles::CTradePileRole *TradeRoleOfPile(game::simulation::CPile *pile)
{
    return reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
}

} // namespace

/* 0x43C370 (thiscall, no arguments; ret 0; returns eax): the id of the first trade pile whose role State is 0, else 0. */
uint32_t game::roles::buildings::CTradingBuildingRole::FirstPileIdWithoutState()
{
    for (int32_t index = 0; index < static_cast<int32_t>(footprint->tradePileCount); ++index) {
        const uint16_t id = pileIds[index];
        game::simulation::CPile *const pile = PileOfId(id);
        if (pile != nullptr && TradeRoleOfPile(pile)->State() == 0)
            return id;
    }
    return 0;
}

/* 0x43E0E0 (thiscall, one argument: the pile kind; ret 4; returns eax): the sum of the amounts (GetAmountByte, slot 10) of the trade
   piles whose kind (GetPileKind, slot 15) is the argument. A negative argument or one of 0x2B and up gives 0 and no loop. */
uint32_t game::roles::buildings::CTradingBuildingRole::SumAmountOfPilesOfKind(int32_t pileKind)
{
    if (pileKind < 0 || pileKind >= 0x2B)
        return 0;
    uint32_t sum = 0;
    for (int32_t index = 0; index < static_cast<int32_t>(footprint->tradePileCount); ++index) {
        game::simulation::CPile *const pile = PileOfId(pileIds[index]);
        if (pile != nullptr && pile->GetPileKind() == static_cast<uint32_t>(pileKind))
            sum += pile->GetAmountByte();
    }
    return sum;
}

/* 0x43E2E0 (thiscall, one argument: the pile kind; ret 4; returns eax): as SumAmountOfPilesOfKind, but each matching pile adds the
   Counter (0x41CB80) of its role instead of its amount. */
uint32_t game::roles::buildings::CTradingBuildingRole::SumCounterOfPilesOfKind(int32_t pileKind)
{
    if (pileKind < 0 || pileKind >= 0x2B)
        return 0;
    uint32_t sum = 0;
    for (int32_t index = 0; index < static_cast<int32_t>(footprint->tradePileCount); ++index) {
        game::simulation::CPile *const pile = PileOfId(pileIds[index]);
        if (pile != nullptr && pile->GetPileKind() == static_cast<uint32_t>(pileKind))
            sum += TradeRoleOfPile(pile)->Counter();
    }
    return sum;
}

/* 0x441B30 (thiscall, no arguments; ret 0; returns eax): the sum of GetAmountByte over the trade piles whose role State is 3. */
uint32_t game::roles::buildings::CTradingBuildingRole::SumAmountOfPilesInState3()
{
    uint32_t sum = 0;
    for (int32_t index = 0; index < static_cast<int32_t>(footprint->tradePileCount); ++index) {
        game::simulation::CPile *const pile = PileOfId(pileIds[index]);
        if (pile == nullptr)
            continue;
        if (TradeRoleOfPile(pile)->State() == 3)
            sum += pile->GetAmountByte();
    }
    return sum;
}

/* 0x441510 (thiscall, no arguments; ret 0; returns eax): the word at +8 (the id) of the first trade pile whose role State is 1 and
   whose amount plus role Counter is not zero; else 0. */
uint32_t game::roles::buildings::CTradingBuildingRole::IdOfFirstPileWithStateOneAndStock()
{
    for (int32_t index = 0; index < static_cast<int32_t>(footprint->tradePileCount); ++index) {
        game::simulation::CPile *const pile = PileOfId(pileIds[index]);
        if (pile == nullptr)
            continue;
        game::roles::piles::CTradePileRole *const role = TradeRoleOfPile(pile);
        if (role->State() != 1)
            continue;
        const uint32_t amount = pile->GetAmountByte();
        if (amount + role->Counter() != 0)
            return pile->id;
    }
    return 0;
}

/* 0x43C370 (thiscall, no arguments; ret 0; returns eax) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_FirstPileIdWithoutState(game::roles::buildings::CTradingBuildingRole *self)
{
    const uint32_t result = self->FirstPileIdWithoutState();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x43E0E0 (thiscall, one argument: the pile kind; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SumAmountOfPilesOfKind(game::roles::buildings::CTradingBuildingRole *self, int32_t pileKind)
{
    const uint32_t result = self->SumAmountOfPilesOfKind(pileKind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x43E2E0 (thiscall, one argument: the pile kind; ret 4; returns eax) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SumCounterOfPilesOfKind(game::roles::buildings::CTradingBuildingRole *self, int32_t pileKind)
{
    const uint32_t result = self->SumCounterOfPilesOfKind(pileKind);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x441B30 (thiscall, no arguments; ret 0; returns eax) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_SumAmountOfPilesInState3(game::roles::buildings::CTradingBuildingRole *self)
{
    const uint32_t result = self->SumAmountOfPilesInState3();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x441510 (thiscall, no arguments; ret 0; returns eax) */
uint32_t CC_THISCALL S4R_CTradingBuildingRole_IdOfFirstPileWithStateOneAndStock(game::roles::buildings::CTradingBuildingRole *self)
{
    const uint32_t result = self->IdOfFirstPileWithStateOneAndStock();
    S4R_NO_TAIL_JUMP();
    return result;
}
