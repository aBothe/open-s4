/* game/CBuildingSupplyPriority.hpp - CBuildingSupplyPriority (RTTI, vtable 0x5D68D4), derived from the persistent base
   CPersistence (CPersistence.hpp). Its constructor 0x488090 takes the tribe (TribeKind) and runs its initializer:
   Romans -> 0x4892A0, Vikings -> 0x489970, Mayans -> 0x48A290, DarkTribe -> none, Trojans -> 0x48AAF0. Each initializer
   starts with InitCommon (0x488B30) and fills the map of the base, a CSupplyKindTable (Table()).
   No fields of its own after the base are known. */
#ifndef S4R_CBUILDINGSUPPLYPRIORITY_HPP
#define S4R_CBUILDINGSUPPLYPRIORITY_HPP

#include "msvc6.h"
#include "game/CPersistence.hpp"
#include "game/TribeKind.hpp"
#include "game/ecosector/supply/CSupplyKindTable.hpp"

namespace game::ecosector::supply {

#define VTBL_CBuildingSupplyPriority ((const void *)0x005D68D4)

struct CBuildingSupplyPriority : game::simulation::CPersistence {
    /* 0x488090 (thiscall, one argument: the tribe; ret 4): the base part, the vtable 0x5D68D4, the tribe's initializer */
    void Construct(game::simulation::TribeKind tribe);
    /* 0x488B30 (thiscall, no arguments, ret 0): the rows of the table that every tribe has */
    void InitCommon();
    /* the tribe initializers (thiscall, no arguments, ret 0): InitCommon, then the rows of the tribe */
    void InitRomans();    /* 0x4892A0 */
    void InitVikings();   /* 0x489970 */
    void InitMayans();    /* 0x48A290 */
    void InitTrojans();   /* 0x48AAF0 */

    /* the map of the base (+4), as the map of maps it is in this class */
    CSupplyKindTable &Table() { return *reinterpret_cast<CSupplyKindTable *>(&map); }
};

}

/* 0x488090 hook entry: the constructor (thiscall, ret 4); returns this, as the original does in eax */
game::ecosector::supply::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(game::ecosector::supply::CBuildingSupplyPriority *self,
                                                                                game::simulation::TribeKind tribe);

/* the tribe initializers (fastcall: the object in ECX, no other arguments; the original is thiscall with ret 0) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x4892A0 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x489970 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x48A290 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(game::ecosector::supply::CBuildingSupplyPriority *self);  /* 0x48AAF0 */

/* 0x488B30 hook entry (ret 0: the object in ECX is the only argument) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitCommon(game::ecosector::supply::CBuildingSupplyPriority *self);

#endif
