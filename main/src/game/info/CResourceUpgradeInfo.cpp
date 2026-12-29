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

game::info::CResourceUpgradeInfo game::info::CResourceUpgradeInfo::s_instance;

namespace game::info {

/* 0x004A8DE0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CResourceUpgradeInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8E00 (virtual slot 1 of CResourceUpgradeInfo, thiscall with no arguments; ret): the record size, 0x34. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CResourceUpgradeInfo_GetSize(game::info::CResourceUpgradeInfo *self) {
    (void)self;
    return game::info::CResourceUpgradeInfo::kSize;
}

/* Hook entry of the constructor 0x004A8DE0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CResourceUpgradeInfo_Construct() {
    game::info::CResourceUpgradeInfo::Instance().Construct();
}
