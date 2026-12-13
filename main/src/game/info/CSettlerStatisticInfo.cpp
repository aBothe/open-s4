/**
 * @file CSettlerStatisticInfo.cpp
 * @brief CSettlerStatisticInfo (namespace game::info; info record at 0x00794868, vtable 0x005D7450, size 0x148)
 * @details
 *   `src/game/info/CSettlerStatisticInfo.cpp` (with `CSettlerStatisticInfo.hpp`)
 *   the constructor 0x004A9120 (`Construct`, hooked) and the slot-1 size function 0x004A9140 (`GetSize`, hooked); the readers (FUN_004ab460, FUN_005530c0) stay original.
 */

/* game/info/CSettlerStatisticInfo.cpp - the constructor and the slot-1 size function of the info record CSettlerStatisticInfo (vtable 0x005D7450,
   object 0x00794868). Both are rebuilt from the original code: the constructor 0x004A9120, the size function
   0x004A9140. */
#include "game/info/CSettlerStatisticInfo.hpp"

namespace game::info {

/* 0x004A9120 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSettlerStatisticInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9140 (virtual slot 1 of CSettlerStatisticInfo, thiscall with no arguments; ret): the record size, 0x148. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSettlerStatisticInfo_GetSize(game::info::CSettlerStatisticInfo *self) {
    (void)self;
    return game::info::CSettlerStatisticInfo::kSize;
}

/* Hook entry of the constructor 0x004A9120: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSettlerStatisticInfo_Construct() {
    game::info::CSettlerStatisticInfo::Instance().Construct();
}
