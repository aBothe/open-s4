/* game/roles/SettlerRoleId.hpp - the settler role ids of S4_Main.exe (the role id that a role's RoleId() returns, from the
   role-name table; the list of RoleCatalog.hpp). Only the ids that the rebuilt code uses by name are here; the others are
   in RoleCatalog.hpp.
   Confirmed by a RoleId() in the rebuilt code: CARRIER (CCarrierRole is 1 by its vtable 0x5C6904, see RoleCatalog),
   FREE_WORKER 5, GARDENER 0xD, DARK_GARDENER 0xE, MUSHROOM_FARMER 0xF, PRIEST 9, FLEE 0x12, THIEF 0x13, DONKEY 0x14, DOOR 0x15.
   From RoleCatalog only (not confirmed by a rebuilt RoleId()): HOUSE_WORKER 4, PLANTER 6, HUNTER 8, PIONEER 0xB,
   GEOLOGIST 0xC, SHAMAN 0x10, SLAVE 0x11, TOWER_SOLDIER 0x16, SQUAD_LEADER 0x17. */
#ifndef S4R_GAME_ROLES_SETTLERROLEID_HPP
#define S4R_GAME_ROLES_SETTLERROLEID_HPP

namespace game {
namespace roles {

enum class SettlerRoleId : int {
    CARRIER        = 0x01,
    HOUSE_WORKER   = 0x04,
    FREE_WORKER    = 0x05,
    PLANTER        = 0x06,
    HUNTER         = 0x08,
    PRIEST         = 0x09,
    PIONEER        = 0x0B,
    GEOLOGIST      = 0x0C,
    GARDENER       = 0x0D,
    DARK_GARDENER  = 0x0E,
    MUSHROOM_FARMER = 0x0F,
    SHAMAN         = 0x10,
    SLAVE          = 0x11,
    FLEE           = 0x12,
    THIEF          = 0x13,
    DONKEY         = 0x14,
    DOOR           = 0x15,
    TOWER_SOLDIER  = 0x16,
    SQUAD_LEADER   = 0x17,
};

}
}

#endif
