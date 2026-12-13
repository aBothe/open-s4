/**
 * @file CSettlerProductionInfo.cpp
 * @brief CSettlerProductionInfo (namespace game::info; info record at 0x00794108, vtable 0x005D745C, size 0xA0)
 * @details
 *   `src/game/info/CSettlerProductionInfo.cpp` (with `CSettlerProductionInfo.hpp`)
 *   the constructor 0x004A9160 (`Construct`, hooked) and the slot-1 size function 0x004A9180 (`GetSize`, hooked); the readers (FUN_004ab4e0) stay original.
 */

/* game/info/CSettlerProductionInfo.cpp - the constructor and the slot-1 size function of the info record CSettlerProductionInfo (vtable 0x005D745C,
   object 0x00794108). Both are rebuilt from the original code: the constructor 0x004A9160, the size function
   0x004A9180. */
#include "game/info/CSettlerProductionInfo.hpp"

namespace game::info {

/* 0x004A9160 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSettlerProductionInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9180 (virtual slot 1 of CSettlerProductionInfo, thiscall with no arguments; ret): the record size, 0xA0. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSettlerProductionInfo_GetSize(game::info::CSettlerProductionInfo *self) {
    (void)self;
    return game::info::CSettlerProductionInfo::kSize;
}

/* Hook entry of the constructor 0x004A9160: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSettlerProductionInfo_Construct() {
    game::info::CSettlerProductionInfo::Instance().Construct();
}
