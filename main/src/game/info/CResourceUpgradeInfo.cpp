/**
 * @file CResourceUpgradeInfo.cpp
 * @brief CResourceUpgradeInfo (namespace game::info; info record at 0x00794AB8, vtable 0x005D73B4, size 0x34)
 * @details
 *   `src/game/info/CResourceUpgradeInfo.cpp` (with `CResourceUpgradeInfo.hpp`)
 *   the constructor 0x004A8DE0 (`Construct`, hooked) and the slot-1 size function 0x004A8E00 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CResourceUpgradeInfo.cpp - the constructor and the slot-1 size function of the info record CResourceUpgradeInfo (vtable 0x005D73B4,
   object 0x00794AB8). Both are rebuilt from the original code: the constructor 0x004A8DE0, the size function
   0x004A8E00. */
#include "game/info/CResourceUpgradeInfo.hpp"

alignas(4) uint8_t game::info::CResourceUpgradeInfo::s_storage[game::info::CResourceUpgradeInfo::kSize];

namespace game::info {

/* 0x004A8DE0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CResourceUpgradeInfo::CResourceUpgradeInfo() {
    firstDword = 0;
}

void CResourceUpgradeInfo::ConstructInstance() {
    new (&Instance()) CResourceUpgradeInfo();
}

} /* namespace game::info */

/* 0x004A8E00 (virtual slot 1 of CResourceUpgradeInfo, thiscall with no arguments; ret): the record size, 0x34. The object
   (ECX) is not used. */
