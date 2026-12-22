/* game/roles/TypedBuildingRole.hpp - a view of the first fields after IBuildingRole (0x178 bytes) that the building roles
   share, for code that holds a role without knowing its class (CBuilding::Refresh, the house worker). No class of the
   original: each role class declares the same fields under its own names. */
#ifndef S4R_TYPEDBUILDINGROLE_HPP
#define S4R_TYPEDBUILDINGROLE_HPP

#include "msvc6.h"
#include "game/roles/IBuildingRole.hpp"

namespace game::roles {

class TypedBuildingRole : public IBuildingRole {
public:
    uint8_t *typeRecord; /* +0x178: the building type's record (table 0x68CFB0, 0x350-byte records) */
    uint8_t  byte17C;    /* +0x17C: the role's first byte of its own (the house worker takes its work place mark from it) */
};

/* IBuildingRole has fields, so the class is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(TypedBuildingRole, typeRecord) == 0x178, "typeRecord");
static_assert(offsetof(TypedBuildingRole, byte17C) == 0x17C, "byte17C");
#pragma clang diagnostic pop

}

#endif
