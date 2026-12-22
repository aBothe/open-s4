/* game/roles/buildings/CTradingBuildingRole.hpp - the trading building's role (RTTI CTradingBuildingRole, vtable 0x5C639C),
   derived from IBuildingRole (game/roles/IBuildingRole.hpp). The object is built by the original code; its size is not
   confirmed (the fields used by the original reach +0x2B0).
   Rebuilt here: slot 0 (type id), slot 10, slot 13, slot 19 (SetTarget), slot 28 (kind).
   Still original: the scalar deleting destructor (slot 2, 0x43B3D0) and its body (0x43B3F0, EH-framed, it frees the vector
   at +0x2AC through 0x4B1180), the dump (slot 1, 0x43BB40), slots 3, 5, 6, 7, 8, 11, 12, 14, 17 and 22 (the EH-framed
   0x43D800), 23 (the EH-framed 0x441640), and the shared slots of the interface.

   Fields after the interface's 0x178 bytes (only the ones used by the rebuilt slots are named):
     +0x178 footprint: the record of the footprint table (0x68CFB0, 0x350-byte records) chosen by slot 7 (not rebuilt)
     +0x2AC: the vector of object ids (the body of the destructor frees it; not named here) */
#ifndef S4R_CTRADINGBUILDINGROLE_HPP
#define S4R_CTRADINGBUILDINGROLE_HPP

#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"
#include "game/buildings/BuildingFootprint.hpp"

/* CTradingBuildingRole.cpp */

namespace game {
namespace roles {
namespace buildings {

class CTradingBuildingRole : public IBuildingRole {
public:
    /* 0x43B3B0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x6293E4) */
    int TypeId();

    /* 0x43C610 (thiscall, two arguments, the first unused; ret 8): virtual slot 19. Sets the target id (+0x08) to the second
       argument and byte +0x1D to 1. */
    void SetTarget(int unused, uint16_t target);

    /* 0x43B3C0 (thiscall, no arguments; ret 0): virtual slot 10, returns true */
    bool ReturnTrueSlot10();

    /* 0x43B390 (thiscall, one argument; ret 4): virtual slot 13, returns 0 */
    int ReturnZeroSlot13(int unused);

    /* 0x43B3A0 (thiscall, no arguments; ret 0): virtual slot 28, the kind number of the trading building (0xD) */
    int KindSlot28();

    /* fields after the interface's 0x178 bytes; only those used by rebuilt code are named */
    game::buildings::BuildingFootprint *footprint; /* +0x178 */
    uint8_t   pad17C[0x264 - 0x17C];
    uint16_t *pileIds; /* +0x264: the ids of the trade piles, footprint->tradePileCount of them */
};

/* IBuildingRole has fields, so the class is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CTradingBuildingRole, footprint) == 0x178, "footprint");
static_assert(offsetof(CTradingBuildingRole, pileIds) == 0x264, "pileIds");
#pragma clang diagnostic pop

}
}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
int CC_THISCALL S4R_CTradingBuildingRole_TypeId(game::roles::buildings::CTradingBuildingRole *self);
void CC_THISCALL S4R_CTradingBuildingRole_SetTarget(game::roles::buildings::CTradingBuildingRole *self, int unused, int target);
uint8_t CC_THISCALL S4R_CTradingBuildingRole_ReturnTrueSlot10(game::roles::buildings::CTradingBuildingRole *self);
int CC_THISCALL S4R_CTradingBuildingRole_ReturnZeroSlot13(game::roles::buildings::CTradingBuildingRole *self, int unused);
int CC_THISCALL S4R_CTradingBuildingRole_KindSlot28(game::roles::buildings::CTradingBuildingRole *self);

#endif
