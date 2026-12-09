/* game/CBuildingSupplyPriority.hpp - CBuildingSupplyPriority (RTTI, vtable 0x5D68D4), derived from the persistent base
   CPersistence (CPersistence.hpp). Its constructor 0x488090 takes the kind (0..4) and runs the kind's initializer:
   0 -> 0x4892A0, 1 -> 0x489970, 2 -> 0x48A290, 3 -> none, 4 -> 0x48AAF0 (those are still original code).
   The class's own fields after the base are not known yet (the size of the object is the caller's allocation). */
#ifndef S4R_CBUILDINGSUPPLYPRIORITY_HPP
#define S4R_CBUILDINGSUPPLYPRIORITY_HPP

#include "msvc6.h"
#include "game/CPersistence.hpp"

namespace game {

#define VTBL_CBuildingSupplyPriority ((const void *)0x005D68D4)

/* the tribe whose supply priorities an object holds (the kind byte of its constructor). Kind 3 has no initializer. */
enum class TribeKind : uint8_t {
    Romans = 0,
    Mayans = 1,
    Vikings = 2,
    DarkTribe = 3,   /* AI-only in the game: no building supply priority, so no initializer */
    Trojans = 4,
};

struct CBuildingSupplyPriority : CPersistence {
    /* 0x488090 (thiscall, one argument: the kind; ret 4): the base part, the vtable 0x5D68D4, the kind's initializer */
    void Construct(unsigned kind);
};

}

/* 0x488090 hook entry: the constructor (thiscall, ret 4); returns this, as the original does in eax */
game::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(game::CBuildingSupplyPriority *self,
                                                                                unsigned kind);

/* the kind initializers (fastcall: the object in ECX, no other arguments; the original is thiscall with ret 0) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(void *self);  /* 0x4892A0 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(void *self);  /* 0x489970 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(void *self);  /* 0x48A290 */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(void *self);  /* 0x48AAF0 */

#endif
