/**
 * @file CStorageSideBarInfo.cpp
 * @brief CStorageSideBarInfo (namespace game::info; info record at 0x00794078, vtable 0x005D7510, size 0x60)
 * @details
 *   `src/game/info/CStorageSideBarInfo.cpp` (with `CStorageSideBarInfo.hpp`)
 *   the constructor 0x004A9530 (`Construct`, hooked) and the slot-1 size function 0x004A9550 (`GetSize`, hooked); the readers (CStorageBuildingRole::SetKeyState) are rebuilt.
 */

/* game/info/CStorageSideBarInfo.cpp - the constructor and the slot-1 size function of the info record CStorageSideBarInfo (vtable 0x005D7510,
   object 0x00794078). Both are rebuilt from the original code: the constructor 0x004A9530, the size function
   0x004A9550. */
#include "game/info/CStorageSideBarInfo.hpp"

game::info::CStorageSideBarInfo game::info::CStorageSideBarInfo::s_instance;

namespace game::info {

/* 0x004A9530 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CStorageSideBarInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9550 (virtual slot 1 of CStorageSideBarInfo, thiscall with no arguments; ret): the record size, 0x60. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CStorageSideBarInfo_GetSize(game::info::CStorageSideBarInfo *self) {
    (void)self;
    return game::info::CStorageSideBarInfo::kSize;
}

/* Hook entry of the constructor 0x004A9530: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CStorageSideBarInfo_Construct() {
    game::info::CStorageSideBarInfo::Instance().Construct();
}
