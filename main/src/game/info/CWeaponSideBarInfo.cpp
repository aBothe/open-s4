/**
 * @file CWeaponSideBarInfo.cpp
 * @brief CWeaponSideBarInfo (namespace game::info; info record at 0x00794828, vtable 0x005D74E0, size 0x3C)
 * @details
 *   `src/game/info/CWeaponSideBarInfo.cpp` (with `CWeaponSideBarInfo.hpp`)
 *   the constructor 0x004A9430 (`Construct`, hooked) and the slot-1 size function 0x004A9450 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CWeaponSideBarInfo.cpp - the constructor and the slot-1 size function of the info record CWeaponSideBarInfo (vtable 0x005D74E0,
   object 0x00794828). Both are rebuilt from the original code: the constructor 0x004A9430, the size function
   0x004A9450. */
#include "game/info/CWeaponSideBarInfo.hpp"

game::info::CWeaponSideBarInfo game::info::CWeaponSideBarInfo::s_instance;

namespace game::info {

/* 0x004A9430 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CWeaponSideBarInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9450 (virtual slot 1 of CWeaponSideBarInfo, thiscall with no arguments; ret): the record size, 0x3C. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CWeaponSideBarInfo_GetSize(game::info::CWeaponSideBarInfo *self) {
    (void)self;
    return game::info::CWeaponSideBarInfo::kSize;
}

/* Hook entry of the constructor 0x004A9430: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CWeaponSideBarInfo_Construct() {
    game::info::CWeaponSideBarInfo::Instance().Construct();
}
