/* game/CBuildingSupplyPriority.hpp - CBuildingSupplyPriority (RTTI, vtable 0x5D68D4), derived from the persistent base
   CPersistence (CPersistence.hpp). Its constructor 0x488090 takes the tribe (RaceKind) and runs its initializer:
   Romans -> 0x4892A0, Vikings -> 0x489970, Mayans -> 0x48A290, DarkTribe -> none, Trojans -> 0x48AAF0. Each initializer
   starts with InitCommon (0x488B30) and fills the map of the base, a CSupplyKindTable (Table()).
   No fields of its own after the base are known. */
#ifndef S4R_CBUILDINGSUPPLYPRIORITY_HPP
#define S4R_CBUILDINGSUPPLYPRIORITY_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/persistence/CPersistence.hpp"
#include "game/RaceKind.hpp"
#include "game/BuildingKind.hpp"
#include "game/GoodKind.hpp"
#include "game/ecosector/supply/BuildingSupplyPriority.hpp"
#include "game/ecosector/supply/CSupplyKindTable.hpp"

namespace game::ecosector::supply {

#define VTBL_CBuildingSupplyPriority ((const void *)EXE_ADDRESS(0x005D68D4))

struct CBuildingSupplyPriority : game::persistence::CPersistence {
    /* 0x488090 (thiscall, one argument: the tribe; ret 4): the base part, the vtable 0x5D68D4, the tribe's initializer */
    void Construct(game::RaceKind tribe);
    /* 0x4882D0 (thiscall, one argument: the stream; ret 4; returns this): the constructor from a stream. The base with an
       empty table, the vtable, then: an unsigned long (not used), the version (must be 1; else the invalid-map exception),
       the number of buildings and per building its kind, the number of goods and that many pairs of good and priority
       (all int). The row of a building that is in the table already is replaced. */
    CBuildingSupplyPriority *ConstructForLoad(msvc6::IStream &stream);
    /* 0x4881C0 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x0064EDB0 (not named yet) */
    int32_t ReturnGlobal64EDB0();
    /* 0x48C350 (thiscall, no arguments; ret 0; virtual slot 7) and 0x48C360 (the same code; virtual slot 6): the address of
       the map's header pointer, `map.head` (+8 of the object, the Tree's _Head field; see CPersistence.hpp). Nothing is read. */
    void *MapHeadAddress();
    /* 0x488B30 (thiscall, no arguments, ret 0): the rows of the table that every tribe has */
    void InitCommon();
    /* the tribe initializers (thiscall, no arguments, ret 0): InitCommon, then the rows of the tribe */
    void InitRomans();    /* 0x4892A0 */
    void InitVikings();   /* 0x489970 */
    void InitMayans();    /* 0x48A290 */
    void InitTrojans();   /* 0x48AAF0 */

    /* 0x4887F0 (thiscall, ret 8): write the buildings that are supplied with the good, in the order of their ids, each with
       its priority; returns how many. The caller provides the room: there is no bound. */
    int BuildingsSuppliedWith(game::GoodKind good, BuildingSupplyPriority *out);
    /* 0x4888D0 (thiscall, ret 4): how many buildings are supplied with the good. No caller found. */
    int CountBuildingsSuppliedWith(game::GoodKind good);
    /* 0x488990 (thiscall, ret 8): set the priorities of the good from a list as BuildingsSuppliedWith writes it. The values
       are taken in order; the building ids of the list are not read. */
    void SetPriorities(game::GoodKind good, const BuildingSupplyPriority *in);
    /* 0x488A60 (thiscall, ret 0xC): add change to the priority of the good in the building, kept in 0..100. A building that
       is not in the table is left alone; a good that the building is not supplied with is added to it, starting from 0. */
    void ChangePriority(game::GoodKind good, game::BuildingKind building, int change);

    /* 0x488630 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump of the table, one line of numbers.
       See CBuildingSupplyPriority_Dump.cpp. */
    void Dump(msvc6::OStream &os);

    /* 0x497DA0 (thiscall, no arguments; ret 0): the destructor body: the table's destructor on the map at +4. The original
       also calls begin() (0x48C9B0) after the full clear and drops the result. */
    void DestroyTable();

    /* the map of the base (+4), as the map of maps it is in this class */
    CSupplyKindTable &Table() { return *reinterpret_cast<CSupplyKindTable *>(&map); }
};

}

int32_t CC_THISCALL S4R_CBuildingSupplyPriority_ReturnGlobal64EDB0(game::ecosector::supply::CBuildingSupplyPriority *self);
void *CC_THISCALL S4R_CBuildingSupplyPriority_MapHeadAddress_48C350(game::ecosector::supply::CBuildingSupplyPriority *self); /* 0x48C350 (slot 7) */
void *CC_THISCALL S4R_CBuildingSupplyPriority_MapHeadAddress_48C360(game::ecosector::supply::CBuildingSupplyPriority *self); /* 0x48C360 (slot 6) */

/* 0x488090 hook entry: the constructor (thiscall, ret 4); returns this, as the original does in eax */
game::ecosector::supply::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(game::ecosector::supply::CBuildingSupplyPriority *self,
                                                                                game::RaceKind tribe);

/* 0x4882D0 hook entry (thiscall, ret 4; returns this) */
game::ecosector::supply::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_ConstructForLoad(
    game::ecosector::supply::CBuildingSupplyPriority *self, msvc6::IStream *stream);

/* the tribe initializers (fastcall: the object in ECX, no other arguments; the original is thiscall with ret 0) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x4892A0 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x489970 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x48A290 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x48AAF0 */

/* 0x497DA0 hook entry (thiscall, ret 0) */
void CC_THISCALL S4R_CBuildingSupplyPriority_DestroyTable(game::ecosector::supply::CBuildingSupplyPriority *self);

/* 0x488B30 hook entry (ret 0: the object in ECX is the only argument) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitCommon(game::ecosector::supply::CBuildingSupplyPriority *self);

/* hook entries of the priority functions */
int CC_THISCALL S4R_CBuildingSupplyPriority_BuildingsSuppliedWith(game::ecosector::supply::CBuildingSupplyPriority *self,
    game::GoodKind good, game::ecosector::supply::BuildingSupplyPriority *out);                /* 0x4887F0 */
int CC_THISCALL S4R_CBuildingSupplyPriority_CountBuildingsSuppliedWith(game::ecosector::supply::CBuildingSupplyPriority *self,
    game::GoodKind good);                                                                      /* 0x4888D0 */
void CC_THISCALL S4R_CBuildingSupplyPriority_SetPriorities(game::ecosector::supply::CBuildingSupplyPriority *self,
    game::GoodKind good, const game::ecosector::supply::BuildingSupplyPriority *in);           /* 0x488990 */
void CC_THISCALL S4R_CBuildingSupplyPriority_ChangePriority(game::ecosector::supply::CBuildingSupplyPriority *self,
    game::GoodKind good, int building, int change);                 /* 0x488A60 */
void CC_THISCALL S4R_CBuildingSupplyPriority_Dump(game::ecosector::supply::CBuildingSupplyPriority *self, void *stream); /* 0x488630 */

#endif
