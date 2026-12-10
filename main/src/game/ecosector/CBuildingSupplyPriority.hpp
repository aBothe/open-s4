/* game/CBuildingSupplyPriority.hpp - CBuildingSupplyPriority (RTTI, vtable 0x5D68D4), derived from the persistent base
   CPersistence (CPersistence.hpp). Its constructor 0x488090 takes the tribe (TribeKind) and runs its initializer:
   Romans -> 0x4892A0, Mayans -> 0x489970, Vikings -> 0x48A290, DarkTribe -> none, Trojans -> 0x48AAF0
   (those are still original code).
   The class's own fields after the base are not known yet (the size of the object is the caller's allocation). */
#ifndef S4R_CBUILDINGSUPPLYPRIORITY_HPP
#define S4R_CBUILDINGSUPPLYPRIORITY_HPP

#include "msvc6.h"
#include "game/CPersistence.hpp"
#include "game/TribeKind.hpp"

namespace game::ecosector {

#define VTBL_CBuildingSupplyPriority ((const void *)0x005D68D4)

struct CBuildingSupplyPriority : game::simulation::CPersistence {
    /* 0x488090 (thiscall, one argument: the tribe; ret 4): the base part, the vtable 0x5D68D4, the tribe's initializer */
    void Construct(game::simulation::TribeKind tribe);
};

}

/* 0x488090 hook entry: the constructor (thiscall, ret 4); returns this, as the original does in eax */
game::ecosector::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(game::ecosector::CBuildingSupplyPriority *self,
                                                                                game::simulation::TribeKind tribe);

/* the tribe initializers (fastcall: the object in ECX, no other arguments; the original is thiscall with ret 0) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(void *self);  /* 0x4892A0 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(void *self);  /* 0x489970 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(void *self);  /* 0x48A290 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(void *self);  /* 0x48AAF0 */

#endif
