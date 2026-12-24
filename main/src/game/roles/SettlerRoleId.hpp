/* game/roles/SettlerRoleId.hpp - the settler kinds of S4_Main.exe: the role id that a settler role's RoleId() or Kind()
   returns, and the type byte of the settler's role table (0x72E148, read by CSettlers::CreateRole). Every id known
   so far is here, in value order; RoleCatalog.hpp has the role classes and their status.
   Confirmed by a RoleId() in the rebuilt code: CARRIER (CCarrierRole is 1 by its vtable 0x5C6904, see RoleCatalog),
   FREE_WORKER 5, GARDENER 0xD, DARK_GARDENER 0xE, MUSHROOM_FARMER 0xF, PRIEST 9, FLEE 0x12, THIEF 0x13, DONKEY 0x14, DOOR 0x15.
   From RoleCatalog only (not confirmed by a rebuilt RoleId()): HOUSE_WORKER 4, PLANTER 6, HUNTER 8, PIONEER 0xB,
   GEOLOGIST 0xC, SHAMAN 0x10, SLAVE 0x11, TOWER_SOLDIER 0x16, SQUAD_LEADER 0x17.
   From the type cases of CSettlers::CreateRole only (no RoleId() or RoleCatalog id yet): DIGGER 2, BUILDER 3,
   SOLDIER 7, SABOTEUR 0xA. Kinds without any known id (none found in the role table) cannot be listed here. */
#ifndef S4R_GAME_ROLES_SETTLERROLEID_HPP
#define S4R_GAME_ROLES_SETTLERROLEID_HPP

namespace game {
namespace roles {

enum class SettlerRoleId : int {
    CARRIER         = 0x01,
    DIGGER          = 0x02,
    BUILDER         = 0x03,
    HOUSE_WORKER    = 0x04,
    FREE_WORKER     = 0x05,
    PLANTER         = 0x06,
    SOLDIER         = 0x07,
    HUNTER          = 0x08,
    PRIEST          = 0x09,
    SABOTEUR        = 0x0A,
    PIONEER         = 0x0B,
    GEOLOGIST       = 0x0C,
    GARDENER        = 0x0D,
    DARK_GARDENER   = 0x0E,
    MUSHROOM_FARMER = 0x0F,
    SHAMAN          = 0x10,
    SLAVE           = 0x11,
    FLEE            = 0x12,
    THIEF           = 0x13,
    DONKEY          = 0x14,
    DOOR            = 0x15,
    TOWER_SOLDIER   = 0x16,
    SQUAD_LEADER    = 0x17,
    HJB             = 0x18,   /* from the role loader CSettlers::LoadRole: the CHJBRole cast */
};

}
}

#endif
