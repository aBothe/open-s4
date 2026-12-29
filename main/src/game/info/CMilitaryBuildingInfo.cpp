/**
 * @file CMilitaryBuildingInfo.cpp
 * @brief CMilitaryBuildingInfo (namespace game::info; info record at 0x00794250, vtable 0x005D73C0, size 0x3C)
 * @details
 *   `src/game/info/CMilitaryBuildingInfo.cpp` (with `CMilitaryBuildingInfo.hpp`)
 *   the constructor 0x004A8E20 (`Construct`, hooked) and the slot-1 size function 0x004A8E40 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CMilitaryBuildingInfo.cpp - the constructor and the slot-1 size function of the info record CMilitaryBuildingInfo (vtable 0x005D73C0,
   object 0x00794250). Both are rebuilt from the original code: the constructor 0x004A8E20, the size function
   0x004A8E40. */
#include "game/info/CMilitaryBuildingInfo.hpp"

game::info::CMilitaryBuildingInfo game::info::CMilitaryBuildingInfo::s_instance;

namespace game::info {

/* 0x004A8E20 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CMilitaryBuildingInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8E40 (virtual slot 1 of CMilitaryBuildingInfo, thiscall with no arguments; ret): the record size, 0x3C. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CMilitaryBuildingInfo_GetSize(game::info::CMilitaryBuildingInfo *self) {
    (void)self;
    return game::info::CMilitaryBuildingInfo::kSize;
}

/* Hook entry of the constructor 0x004A8E20: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CMilitaryBuildingInfo_Construct() {
    game::info::CMilitaryBuildingInfo::Instance().Construct();
}
