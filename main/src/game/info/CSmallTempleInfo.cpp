/**
 * @file CSmallTempleInfo.cpp
 * @brief CSmallTempleInfo (namespace game::info; info record at 0x007944A8, vtable 0x005D73E4, size 0x1C)
 * @details
 *   `src/game/info/CSmallTempleInfo.cpp` (with `CSmallTempleInfo.hpp`)
 *   the constructor 0x004A8EE0 (`Construct`, hooked) and the slot-1 size function 0x004A8F00 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CSmallTempleInfo.cpp - the constructor and the slot-1 size function of the info record CSmallTempleInfo (vtable 0x005D73E4,
   object 0x007944A8). Both are rebuilt from the original code: the constructor 0x004A8EE0, the size function
   0x004A8F00. */
#include "game/info/CSmallTempleInfo.hpp"

game::info::CSmallTempleInfo game::info::CSmallTempleInfo::s_instance;

namespace game::info {

/* 0x004A8EE0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSmallTempleInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8F00 (virtual slot 1 of CSmallTempleInfo, thiscall with no arguments; ret): the record size, 0x1C. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSmallTempleInfo_GetSize(game::info::CSmallTempleInfo *self) {
    (void)self;
    return game::info::CSmallTempleInfo::kSize;
}

/* Hook entry of the constructor 0x004A8EE0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSmallTempleInfo_Construct() {
    game::info::CSmallTempleInfo::Instance().Construct();
}
