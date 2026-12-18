/**
 * @file CBuildingSupplyPriority.cpp
 * @brief CBuildingSupplyPriority
 * @details
 *   The constructor 0x488090 (hook): the base part, the vtable, then the tribe's initializer through the jump table 0x4881A4.
 *   `InitCommon` (0x488B30) and the four tribe initializers (hooks) fill the table: per building, the priority of each good it is supplied with, read from the configuration variables of BUILDINGSUPPLYPRIORITY. Rows and the goods inside a row are written in the order of the original, which decides the shape of the trees.
 *   Selftest against the original code: `tools\test\priority_selftest.py`.
 */

/*
 * The constructor's single argument is the tribe (a dword at [esp+4] of the entry; TribeKind). The original reads its low byte twice
 * (al and cl both come from that one dword) for the base's +4 and +5 bytes: kept (see BUGS.md).
 */
#include "s4.h"
#include "game/BuildingKind.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/ecosector/supply/SupplyKindEntry.hpp"
#include "game/ecosector/supply/SupplyKindTableEntry.hpp"
#include "game/ecosector/supply/SupplyPriority.hpp"
#include "game/ecosector/supply/SupplyPriorityVars.hpp"

namespace game::ecosector::supply {

namespace {

using Building = game::simulation::BuildingKind;
using Good = game::simulation::GoodKind;
using Tribe = game::simulation::TribeKind;
using Vars = SupplyPriorityVars;

template <int N> CSupplyKindMap MakeRow(const SupplyPriority (&row)[N])
{
    uint8_t functor = 0;
    CSupplyKindMap priorities;
    priorities.Construct(&functor, 0, &functor);
    for (const SupplyPriority &entry : row) {
        int good = static_cast<int>(entry.good);
        *priorities.At(&good) = entry.priority;
    }
    return priorities;
}

/* table[building] = row, with the row of a new building created by insert() */
template <int N> void InsertRow(CSupplyKindTable &table, Building building, const SupplyPriority (&row)[N])
{
    CSupplyKindMap priorities = MakeRow(row);
    uint8_t functor = 0;
    int key = static_cast<int>(building);
    CSupplyKindMap empty;
    SupplyKindTableEntry entry;
    entry.Construct(&key, empty.ConstructUnique(&functor, &functor));
    SupplyInsertResult<SupplyKindTableNode> result;
    CSupplyKindMap &target = table.Insert(&result, &entry)->node->value.priorities;
    entry.priorities.Destroy();
    empty.Destroy();
    target.Assign(&priorities);
    priorities.Destroy();
}

/* table[building] = row, with the row of a new building created by operator[] */
template <int N> void IndexRow(CSupplyKindTable &table, Building building, const SupplyPriority (&row)[N])
{
    CSupplyKindMap priorities = MakeRow(row);
    int key = static_cast<int>(building);
    table.At(&key)->Assign(&priorities);
    priorities.Destroy();
}

}

/* 0x488B30 */
void CBuildingSupplyPriority::InitCommon()
{
    CSupplyKindTable &table = Table();
    {
        const SupplyPriority row[] = {
            {Good::Bread, Vars::BreadCoalmine().m_shared},
            {Good::Meat, Vars::MeatCoalmine().m_shared},
            {Good::Fish, Vars::FishCoalmine().m_shared},
        };
        InsertRow(table, Building::Coalmine, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Bread, Vars::BreadIronmine().m_shared},
            {Good::Meat, Vars::MeatIronmine().m_shared},
            {Good::Fish, Vars::FishIronmine().m_shared},
        };
        InsertRow(table, Building::Ironmine, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Bread, Vars::BreadGoldmine().m_shared},
            {Good::Meat, Vars::MeatGoldmine().m_shared},
            {Good::Fish, Vars::FishGoldmine().m_shared},
        };
        InsertRow(table, Building::Goldmine, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Bread, Vars::BreadStonemine().m_shared},
            {Good::Meat, Vars::MeatStonemine().m_shared},
            {Good::Fish, Vars::FishStonemine().m_shared},
        };
        InsertRow(table, Building::Stonemine, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Bread, Vars::BreadSulfurmine().m_shared},
            {Good::Meat, Vars::MeatSulfurmine().m_shared},
            {Good::Fish, Vars::FishSulfurmine().m_shared},
        };
        InsertRow(table, Building::Sulfurmine, row);
    }
    {
        const SupplyPriority row[] = {{Good::Grain, Vars::GrainMill().m_shared}};
        IndexRow(table, Building::Mill, row);
    }
    {
        const SupplyPriority row[] = {{Good::Ironbar, Vars::IronbarVehiclehall().m_shared}};
        IndexRow(table, Building::Vehiclehall, row);
    }
}

/* 0x4892A0 */
void CBuildingSupplyPriority::InitRomans()
{
    InitCommon();
    CSupplyKindTable &table = Table();
    {
        const SupplyPriority row[] = {{Good::Ironbar, Vars::IronbarShipyard().For(Tribe::Romans)}};
        InsertRow(table, Building::Shipyard, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalGoldmelt().For(Tribe::Romans)}};
        InsertRow(table, Building::Smeltgold, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalIronmelt().For(Tribe::Romans)}};
        InsertRow(table, Building::Smeltiron, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalToolsmith().For(Tribe::Romans)},
            {Good::Ironbar, Vars::IronbarToolsmith().For(Tribe::Romans)},
        };
        InsertRow(table, Building::Toolsmith, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalWeaponsmith().For(Tribe::Romans)},
            {Good::Ironbar, Vars::IronbarWeaponsmith().For(Tribe::Romans)},
        };
        InsertRow(table, Building::Weaponsmith, row);
    }
    {
        const SupplyPriority row[] = {{Good::Water, Vars::WaterBakery().For(Tribe::Romans)}};
        InsertRow(table, Building::Bakery, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterAnimalfarm().For(Tribe::Romans)},
            {Good::Grain, Vars::GrainAnimalranch().For(Tribe::Romans)},
        };
        IndexRow(table, Building::Animalranch, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterDonkeyfarm().For(Tribe::Romans)},
            {Good::Grain, Vars::GrainDonkeyfarm().For(Tribe::Romans)},
        };
        IndexRow(table, Building::Donkeyranch, row);
    }
}

/* 0x489970 */
void CBuildingSupplyPriority::InitVikings()
{
    InitCommon();
    CSupplyKindTable &table = Table();
    {
        const SupplyPriority row[] = {{Good::Water, Vars::WaterMeadmakerhut().For(Tribe::Vikings)}};
        InsertRow(table, Building::Meadmakerhut, row);
    }
    {
        const SupplyPriority row[] = {{Good::Ironbar, Vars::IronbarShipyard().For(Tribe::Vikings)}};
        InsertRow(table, Building::Shipyard, row);
    }
    {
        const SupplyPriority row[] = {{Good::Log, Vars::LogCharcoalmaker().For(Tribe::Vikings)}};
        InsertRow(table, Building::Charcoalmaker, row);
    }
    {
        const SupplyPriority row[] = {{Good::Log, Vars::LogSawmill().For(Tribe::Vikings)}};
        InsertRow(table, Building::Sawmill, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalGoldmelt().For(Tribe::Vikings)}};
        InsertRow(table, Building::Smeltgold, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalIronmelt().For(Tribe::Vikings)}};
        InsertRow(table, Building::Smeltiron, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalToolsmith().For(Tribe::Vikings)},
            {Good::Ironbar, Vars::IronbarToolsmith().For(Tribe::Vikings)},
        };
        InsertRow(table, Building::Toolsmith, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalWeaponsmith().For(Tribe::Vikings)},
            {Good::Ironbar, Vars::IronbarWeaponsmith().For(Tribe::Vikings)},
        };
        InsertRow(table, Building::Weaponsmith, row);
    }
    {
        const SupplyPriority row[] = {{Good::Water, Vars::WaterBakery().For(Tribe::Vikings)}};
        InsertRow(table, Building::Bakery, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterAnimalfarm().For(Tribe::Vikings)},
            {Good::Grain, Vars::GrainAnimalranch().For(Tribe::Vikings)},
        };
        IndexRow(table, Building::Animalranch, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterDonkeyfarm().For(Tribe::Vikings)},
            {Good::Grain, Vars::GrainDonkeyfarm().For(Tribe::Vikings)},
        };
        IndexRow(table, Building::Donkeyranch, row);
    }
}

/* 0x48A290 */
void CBuildingSupplyPriority::InitMayans()
{
    InitCommon();
    CSupplyKindTable &table = Table();
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalAmmomakerhut().For(Tribe::Mayans)}};
        InsertRow(table, Building::Ammomakerhut, row);
    }
    {
        const SupplyPriority row[] = {{Good::Ironbar, Vars::IronbarShipyard().For(Tribe::Mayans)}};
        InsertRow(table, Building::Shipyard, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalGoldmelt().For(Tribe::Mayans)}};
        InsertRow(table, Building::Smeltgold, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalIronmelt().For(Tribe::Mayans)}};
        InsertRow(table, Building::Smeltiron, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalToolsmith().For(Tribe::Mayans)},
            {Good::Ironbar, Vars::IronbarToolsmith().For(Tribe::Mayans)},
        };
        InsertRow(table, Building::Toolsmith, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalWeaponsmith().For(Tribe::Mayans)},
            {Good::Ironbar, Vars::IronbarWeaponsmith().For(Tribe::Mayans)},
        };
        InsertRow(table, Building::Weaponsmith, row);
    }
    {
        const SupplyPriority row[] = {{Good::Water, Vars::WaterBakery().For(Tribe::Mayans)}};
        InsertRow(table, Building::Bakery, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterAnimalfarm().For(Tribe::Mayans)},
            {Good::Grain, Vars::GrainAnimalranch().For(Tribe::Mayans)},
        };
        InsertRow(table, Building::Animalranch, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterDonkeyfarm().For(Tribe::Mayans)},
            {Good::Grain, Vars::GrainDonkeyfarm().For(Tribe::Mayans)},
        };
        IndexRow(table, Building::Donkeyranch, row);
    }
    {
        const SupplyPriority row[] = {{Good::Water, Vars::WaterTequilamakehut().For(Tribe::Mayans)}};
        IndexRow(table, Building::Tequilamakerhut, row);
    }
}

/* 0x48AAF0 */
void CBuildingSupplyPriority::InitTrojans()
{
    InitCommon();
    CSupplyKindTable &table = Table();
    {
        const SupplyPriority row[] = {
            {Good::Log, Vars::LogAmmomakerhut().For(Tribe::Trojans)},
            {Good::Coal, Vars::CoalAmmomakerhut().For(Tribe::Trojans)},
        };
        InsertRow(table, Building::Ammomakerhut, row);
    }
    {
        const SupplyPriority row[] = {{Good::Log, Vars::LogSawmill().For(Tribe::Trojans)}};
        InsertRow(table, Building::Sawmill, row);
    }
    {
        const SupplyPriority row[] = {{Good::Ironbar, Vars::IronbarShipyard().For(Tribe::Trojans)}};
        InsertRow(table, Building::Shipyard, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalGoldmelt().For(Tribe::Trojans)}};
        InsertRow(table, Building::Smeltgold, row);
    }
    {
        const SupplyPriority row[] = {{Good::Coal, Vars::CoalIronmelt().For(Tribe::Trojans)}};
        InsertRow(table, Building::Smeltiron, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalToolsmith().For(Tribe::Trojans)},
            {Good::Ironbar, Vars::IronbarToolsmith().For(Tribe::Trojans)},
        };
        InsertRow(table, Building::Toolsmith, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Coal, Vars::CoalWeaponsmith().For(Tribe::Trojans)},
            {Good::Ironbar, Vars::IronbarWeaponsmith().For(Tribe::Trojans)},
        };
        InsertRow(table, Building::Weaponsmith, row);
    }
    {
        const SupplyPriority row[] = {{Good::Water, Vars::WaterBakery().For(Tribe::Trojans)}};
        InsertRow(table, Building::Bakery, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterAnimalfarm().For(Tribe::Trojans)},
            {Good::Grain, Vars::GrainAnimalranch().For(Tribe::Trojans)},
        };
        IndexRow(table, Building::Animalranch, row);
    }
    {
        const SupplyPriority row[] = {
            {Good::Water, Vars::WaterDonkeyfarm().For(Tribe::Trojans)},
            {Good::Grain, Vars::GrainDonkeyfarm().For(Tribe::Trojans)},
        };
        IndexRow(table, Building::Donkeyranch, row);
    }
}

/* 0x488090 (thiscall, ret 4): the base part, the vtable, the tribe's initializer. The object in eax on return
 * is kept by the hook entry below. */
void CBuildingSupplyPriority::Construct(game::simulation::TribeKind tribe)
{
    ConstructBase(static_cast<uint8_t>(tribe), static_cast<uint8_t>(tribe));
    vtable = VTBL_CBuildingSupplyPriority;

    switch (tribe) {
    case Tribe::Romans:    InitRomans(); break;
    case Tribe::Vikings:   InitVikings(); break;
    case Tribe::Mayans:    InitMayans(); break;
    case Tribe::DarkTribe: break;   /* no initializer */
    case Tribe::Trojans:   InitTrojans(); break;
    default:               break;   /* 0x488166: ja 0x48818C */
    }
}

}

using game::ecosector::supply::CBuildingSupplyPriority;

/* hook entries */
CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(CBuildingSupplyPriority *self, game::simulation::TribeKind tribe)
{
    self->Construct(tribe);
    return self;
}

void CC_FASTCALL S4R_CBuildingSupplyPriority_InitCommon(CBuildingSupplyPriority *self)  { self->InitCommon(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(CBuildingSupplyPriority *self)  { self->InitRomans(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(CBuildingSupplyPriority *self) { self->InitVikings(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(CBuildingSupplyPriority *self)  { self->InitMayans(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(CBuildingSupplyPriority *self) { self->InitTrojans(); }

/* 0x4881C0 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x0064EDB0 */
int32_t game::ecosector::supply::CBuildingSupplyPriority::ReturnGlobal64EDB0()
{
    return GAME_VAR(int32_t, 0x0064EDB0);
}

int32_t CC_THISCALL S4R_CBuildingSupplyPriority_ReturnGlobal64EDB0(game::ecosector::supply::CBuildingSupplyPriority *self)
{
    const int32_t result = self->ReturnGlobal64EDB0();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x48C350 (thiscall, no arguments; ret 0; virtual slot 7) and 0x48C360 (virtual slot 6, the same code): the address of the
   map's header pointer, map.head (+8) */
void *game::ecosector::supply::CBuildingSupplyPriority::MapHeadAddress()
{
    return reinterpret_cast<void *>(&map.head);
}

void *CC_THISCALL S4R_CBuildingSupplyPriority_MapHeadAddress_48C350(CBuildingSupplyPriority *self)
{
    void *const result = self->MapHeadAddress();
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_CBuildingSupplyPriority_MapHeadAddress_48C360(CBuildingSupplyPriority *self)
{
    void *const result = self->MapHeadAddress();
    S4R_NO_TAIL_JUMP();
    return result;
}
