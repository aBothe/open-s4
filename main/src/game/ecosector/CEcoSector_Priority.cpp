/**
 * @file CEcoSector_Priority.cpp
 * @brief CEcoSector: the supply and transport priorities of the sector
 * @details
 *   Hooks: `GetSupplyPriorities` (0x49CC40), `SetSupplyPriorities` (0x49CC70), `ChangeSupplyPriority` (0x49CC90), `GetTransportPriorities` (0x49CCB0),
 *   `ChangeTransportPriority` (0x49CCE0). The changes arrive as the commands 0x13A4 (supply) and 0x13A5 (transport).
 *   Boundary, original: 0x56CBB0, called after a transport change.
 *   The originals leave a value in eax (a count, or what the last call left); the rebuilt members are void, as no reader of eax was found at their call sites.
 *   Selftest against the original code: `tools\test\priority_selftest.py`.
 */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"

namespace game::ecosector {

namespace {
#define ORIG_56CBB0 ((void (CC_CDECL *)())0x0056CBB0)
}

/* 0x49CC40 */
void CEcoSector::GetSupplyPriorities(info::CGoodDistributionInfo *record)
{
    if (record)
        record->count = supplyPriority.BuildingsSuppliedWith(record->good, record->entries);
}

/* 0x49CC70 */
void CEcoSector::SetSupplyPriorities(const info::CGoodDistributionInfo *record)
{
    if (record)
        supplyPriority.SetPriorities(record->good, record->entries);
}

/* 0x49CC90: the original takes only the low byte of the change, sign-extended, though the command carries a word */
void CEcoSector::ChangeSupplyPriority(game::simulation::GoodKind good, game::simulation::BuildingKind building, int8_t change)
{
    supplyPriority.ChangePriority(good, building, change);
}

/* 0x49CCB0 */
void CEcoSector::GetTransportPriorities(info::CTransportpriorityInfo *record)
{
    if (record) {
        transportPriority.GoodsByPriority(record->goods);
        record->count = transportPriority.count;
    }
}

/* 0x49CCE0 */
void CEcoSector::ChangeTransportPriority(game::simulation::GoodKind good, int change)
{
    transportPriority.ChangePriority(good, change);
    ORIG_56CBB0();
}

}

using game::ecosector::CEcoSector;

void CC_THISCALL S4R_CEcoSector_GetSupplyPriorities(CEcoSector *self, game::info::CGoodDistributionInfo *record)
{
    self->GetSupplyPriorities(record);
}

void CC_THISCALL S4R_CEcoSector_SetSupplyPriorities(CEcoSector *self, const game::info::CGoodDistributionInfo *record)
{
    self->SetSupplyPriorities(record);
}

void CC_THISCALL S4R_CEcoSector_ChangeSupplyPriority(CEcoSector *self, game::simulation::GoodKind good, int building, int change)
{
    self->ChangeSupplyPriority(good, static_cast<game::simulation::BuildingKind>(building), static_cast<int8_t>(change));
}

void CC_THISCALL S4R_CEcoSector_GetTransportPriorities(CEcoSector *self, game::info::CTransportpriorityInfo *record)
{
    self->GetTransportPriorities(record);
}

void CC_THISCALL S4R_CEcoSector_ChangeTransportPriority(CEcoSector *self, game::simulation::GoodKind good, int change)
{
    self->ChangeTransportPriority(good, change);
}
