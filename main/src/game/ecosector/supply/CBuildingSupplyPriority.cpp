/**
 * @file CBuildingSupplyPriority.cpp
 * @brief CBuildingSupplyPriority
 * @details
 *   The constructor 0x488090 (hook): the map, then the tribe's initializer through the jump table 0x4881A4.
 *   `InitCommon` (0x488B30) and the four tribe initializers (hooks) fill the table: per building, the priority of each good it is supplied with, read from the configuration variables of BUILDINGSUPPLYPRIORITY. Rows and the goods inside a row are written in the order of the original, which decides the shape of the trees.
 *   Selftest against the original code: `tools\test\emu\priority_selftest.py`.
 */

/*
 * The constructor's single argument is the tribe (a dword at [esp+4] of the entry; RaceKind). The original reads its low byte twice
 * (al and cl both come from that one dword) for the base's +4 and +5 bytes: kept (see BUGS.md).
 */
#include "s4.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/BuildingKind.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"
#include "game/ecosector/supply/SupplyKindEntry.hpp"
#include "game/ecosector/supply/SupplyKindTableEntry.hpp"
#include "game/ecosector/supply/SupplyPriority.hpp"
#include "game/ecosector/supply/SupplyPriorityVars.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"
#include "util/GameHeap.hpp"

namespace game::ecosector::supply {

namespace {

using Building = game::BuildingKind;
using Good = game::GoodKind;
using Tribe = game::RaceKind;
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

/* a node of the map: 0x14 bytes of links and element, the colour int after the element (0x24 bytes) */
static_assert(sizeof(game::persistence::PersistenceMapNode) + 4 == 0x24, "the map node is 0x24 bytes");

using game::persistence::PersistenceMapNil;
using game::persistence::PersistenceMapNode;

/* 0x488090, the start of the constructor: the bytes and the map header (after the base's vptr store at 0x4880B8); thiscall, two arguments (the caller's single argument
 * is the kind, its low byte is passed twice: see CBuildingSupplyPriority.cpp) */
void CBuildingSupplyPriority::InitMap(uint8_t a, uint8_t b)
{
    map.compare = a;                                     /* 0x4880C4: mov [esi+4], al */
    map.alloc   = b;                                     /* 0x4880C7: mov [esi+5], cl */
    map.multi   = 0;                                     /* 0x4880CA: mov [esi+0xC], bl (bl = 0) */

    /* 0x4880BE-0x4880DD: the first node of 0x24 bytes. If the nil node does not exist yet it becomes the nil node,
     * otherwise this node is a spare that is freed after the lock (0x48811F). */
    PersistenceMapNode *node = util::NewBytes<PersistenceMapNode>(0x24);   /* 0x4880CD: call 0x5B0242 */
    PersistenceMapNode *unneeded = node;
    node->parent = NULL;                                 /* 0x4880DD: mov [edi+4], ebx */
    msvc6::TreeColor(node) = 1;                          /* 0x4880E0: mov [edi+0x20], 1 (black) */

    char lock[4];                                        /* the std::_Lockit of the map code */
    MSVCP60_Lockit_ctor(lock);                           /* 0x4880E7: call [0x5C1538] */
    if (!PersistenceMapNil::Node()) {                    /* 0x4880ED: cmp [0x77985C], ebx */
        PersistenceMapNil::Node() = node;                /* 0x4880F5: mov [0x77985C], edi */
        node->left = NULL;                               /* 0x4880FB: mov [edi], ebx */
        unneeded = NULL;                                 /* 0x488103: xor ebp, ebp (the node is kept) */
        node->right = NULL;                              /* 0x488105: mov [edx+8], ebx */
    }
    PersistenceMapNil::Refs()++;                         /* 0x488108: inc dword [0x779858] */
    MSVCP60_Lockit_dtor(lock);                           /* 0x488119: call [0x5C1534] */
    if (unneeded)                                        /* 0x48811F: cmp ebp, ebx */
        util::Free(unneeded);                            /* 0x488124: call 0x5AFEF6 */

    /* 0x48812C-0x488147: the header node of the map (0x24 bytes): parent = the nil node, colour red, left and right
     * point to the node itself (as the constructor of CConfigManager's map header does) */
    PersistenceMapNode *nil = PersistenceMapNil::Node();                    /* 0x48812C: mov edi, [0x77985C] */
    PersistenceMapNode *header = util::NewBytes<PersistenceMapNode>(0x24);  /* 0x488134: call 0x5B0242 */
    header->parent = nil;                                /* 0x488139: mov [eax+4], edi */
    msvc6::TreeColor(header) = 0;                        /* 0x48813C: mov [eax+0x20], ebx */
    map.head = header;                                   /* 0x48813F: mov [esi+8], eax */
    map.size = 0;                                        /* 0x488142: mov [esi+0x10], ebx */
    header->left = header;                               /* 0x488145: mov [eax], eax */
    map.head->right = header;                            /* 0x48814D: mov [eax+8], eax */
}

/* 0x488090 (thiscall, ret 4): the map, then the tribe's initializer. The object in eax on return
 * is kept by the hook entry below. */
CBuildingSupplyPriority::CBuildingSupplyPriority(game::RaceKind tribe)
{
    InitMap(static_cast<uint8_t>(tribe), static_cast<uint8_t>(tribe));

    switch (tribe) {
    case Tribe::Romans:    InitRomans(); break;
    case Tribe::Vikings:   InitVikings(); break;
    case Tribe::Mayans:    InitMayans(); break;
    case Tribe::DarkTribe: break;   /* no initializer */
    case Tribe::Trojans:   InitTrojans(); break;
    default:               break;   /* 0x488166: ja 0x48818C */
    }
}

/* 0x4882D0 (thiscall, ret 4). The compare and allocator bytes of the maps are unset stack bytes in the original; they are
 * 0 here (no code reads them). The loaded rows are built in a local map, put into the table as an empty row by insert()
 * and then assigned to the row the insert returns, as table[building] = row does. */
CBuildingSupplyPriority::CBuildingSupplyPriority(msvc6::IStream &stream)
{
    InitMap(0, 0);
    msvc6::UnwindGuard tableGuard([this] { Table().Destroy(); });

    uint32_t unused = 0;
    msvcp_istream_get_ulong(&stream, &unused);
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    int buildings = 0;
    stream >> (&buildings);
    for (int i = 0; i < buildings; ++i) {
        int building = 0;
        stream >> (&building);
        int goods = 0;
        stream >> (&goods);

        CSupplyKindMap row;
        row.map.compare = 0;
        row.map.alloc = 0;
        row.map.multi = 0;
        row.InitHeader();
        msvc6::UnwindGuard rowGuard([&row] { row.Destroy(); });
        for (int j = 0; j < goods; ++j) {
            SupplyKindEntry element = {0, 0};
            stream >> (&element.kind);
            int priority = 0;
            stream >> (&priority);
            SupplyInsertResult<SupplyKindNode> inserted;
            row.Insert(&inserted, &element);
            inserted.node->value.priority = priority;
        }

        uint8_t functor = 0;
        CSupplyKindMap empty;
        empty.Construct(&functor, 0, &functor);
        msvc6::UnwindGuard emptyGuard([&empty] { empty.Destroy(); });
        SupplyKindTableEntry entry;
        entry.Construct(&building, &empty);
        msvc6::UnwindGuard entryGuard([&entry] { entry.DestroyBody(); });
        SupplyInsertResult<SupplyKindTableNode> result;
        CSupplyKindMap &target = Table().Insert(&result, &entry)->node->value.priorities;
        entryGuard.Dismiss();
        entry.DestroyBody();
        emptyGuard.Dismiss();
        empty.Destroy();
        target.Assign(&row);
    }
    tableGuard.Dismiss();
}

}

using game::ecosector::supply::CBuildingSupplyPriority;

CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_ConstructForLoad(CBuildingSupplyPriority *self, msvc6::IStream *stream)
{
    CBuildingSupplyPriority *const result = ::new (static_cast<void *>(self)) CBuildingSupplyPriority(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entries */
CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(CBuildingSupplyPriority *self, game::RaceKind tribe)
{
    return ::new (static_cast<void *>(self)) CBuildingSupplyPriority(tribe);
}

void CC_FASTCALL S4R_CBuildingSupplyPriority_InitCommon(CBuildingSupplyPriority *self)  { self->InitCommon(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(CBuildingSupplyPriority *self)  { self->InitRomans(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(CBuildingSupplyPriority *self) { self->InitVikings(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(CBuildingSupplyPriority *self)  { self->InitMayans(); }
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(CBuildingSupplyPriority *self) { self->InitTrojans(); }

/* 0x4881C0 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x0064EDB0 */
uint32_t game::ecosector::supply::CBuildingSupplyPriority::StampValue() const
{
    return static_cast<uint32_t>(::game::persistence::PersistentClassIds::buildingSupplyPriority);
}

int32_t CC_THISCALL S4R_CBuildingSupplyPriority_ReturnGlobal64EDB0(game::ecosector::supply::CBuildingSupplyPriority *self)
{
    const int32_t result = static_cast<int32_t>(self->CBuildingSupplyPriority::StampValue());
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x48C350 (thiscall, no arguments; ret 0) and 0x48C360 (the same code): the address of the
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

/* 0x497DA0 (thiscall, ret 0): see CBuildingSupplyPriority.hpp */
game::ecosector::supply::CBuildingSupplyPriority::~CBuildingSupplyPriority()
{
    Table().Destroy();
}

void CC_THISCALL S4R_CBuildingSupplyPriority_DestroyTable(game::ecosector::supply::CBuildingSupplyPriority *self)
{
    self->~CBuildingSupplyPriority();
    S4R_NO_TAIL_JUMP();
}
