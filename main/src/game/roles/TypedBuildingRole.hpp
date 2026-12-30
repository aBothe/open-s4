/* game/roles/TypedBuildingRole.hpp - a view of the first fields after IBuildingRole (0x178 bytes) that the building roles
   share, for code that holds a role without knowing its class (CBuilding::Refresh, the house worker). No class of the
   original: each role class declares the same fields under its own names. */
#ifndef S4R_TYPEDBUILDINGROLE_HPP
#define S4R_TYPEDBUILDINGROLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"

namespace game::roles {

class TypedBuildingRole : public IBuildingRole {
public:
    ::game::buildings::BuildingFootprint *typeRecord; /* +0x178: the building type's record (table 0x68CFB0, 0x350-byte records) */
    uint8_t  byte17C;    /* +0x17C: the role's first byte of its own (the house worker takes its work place mark from it) */

    /* 0x42A690 (thiscall, one argument: the object; ret 4; not virtual): the object is skipped when its flag 0x4000000
       (OutOfAction) is set or the type record is missing or its byte +6 is 0. Otherwise each mask word of the record's list
       (vector of dwords at +0x334..+0x338; the first word is row 0, the next rows follow) is scanned from its top bit down:
       every set bit calls CTiling::SetCellBit9 (vtable slot 4) at (x, y) with x = the object's x - record byte 0 - 1 plus the
       bit's distance from the top bit + 1, and y = the object's y - record byte 1 plus the row. Name is a guess (the cells the
       footprint masks mark). */
    void MarkMaskCells(game::simulation::ObjectBase *obj);
};

/* IBuildingRole has fields, so the class is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(TypedBuildingRole, typeRecord) == 0x178, "typeRecord");
static_assert(offsetof(TypedBuildingRole, byte17C) == 0x17C, "byte17C");
#pragma clang diagnostic pop

}

/* the hook entry of TypedBuildingRole::MarkMaskCells (0x42A690, thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_TypedBuildingRole_MarkMaskCells42A690(game::roles::TypedBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x42A690 */

#endif
