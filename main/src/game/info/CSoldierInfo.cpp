/**
 * @file CSoldierInfo.cpp
 * @brief CSoldierInfo (namespace game::info; info record at 0x00794A20, vtable 0x005D7408, size 0x98)
 * @details
 *   `src/game/info/CSoldierInfo.cpp` (with `CSoldierInfo.hpp`)
 *   the constructor 0x004A8FA0 (`Construct`, hooked) and the slot-1 size function 0x004A8FC0 (`GetSize`, hooked); the readers (FUN_004b0320) stay original.
 */

/* game/info/CSoldierInfo.cpp - the constructor and the slot-1 size function of the info record CSoldierInfo (vtable 0x005D7408,
   object 0x00794A20). Both are rebuilt from the original code: the constructor 0x004A8FA0, the size function
   0x004A8FC0. */
#include "game/info/CSoldierInfo.hpp"

namespace game::info {

/* 0x004A8FA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSoldierInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8FC0 (virtual slot 1 of CSoldierInfo, thiscall with no arguments; ret): the record size, 0x98. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSoldierInfo_GetSize(game::info::CSoldierInfo *self) {
    (void)self;
    return game::info::CSoldierInfo::kSize;
}

/* Hook entry of the constructor 0x004A8FA0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSoldierInfo_Construct() {
    game::info::CSoldierInfo::Instance().Construct();
}
