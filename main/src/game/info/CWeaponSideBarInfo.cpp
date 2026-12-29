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

alignas(4) uint8_t game::info::CWeaponSideBarInfo::s_storage[game::info::CWeaponSideBarInfo::kSize];

namespace game::info {

/* 0x004A9430 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CWeaponSideBarInfo::CWeaponSideBarInfo() {
    firstDword = 0;
}

void CWeaponSideBarInfo::ConstructInstance() {
    new (&Instance()) CWeaponSideBarInfo();
}

} /* namespace game::info */

/* 0x004A9450 (virtual slot 1 of CWeaponSideBarInfo, thiscall with no arguments; ret): the record size, 0x3C. The object
   (ECX) is not used. */
