/**
 * @file CResourceCollectorInfo.cpp
 * @brief CResourceCollectorInfo (namespace game::info; info record at 0x00793F20, vtable 0x005D73A8, size 0x18)
 * @details
 *   `src/game/info/CResourceCollectorInfo.cpp` (with `CResourceCollectorInfo.hpp`)
 *   the constructor 0x004A8DA0 (`Construct`, hooked) and the slot-1 size function 0x004A8DC0 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CResourceCollectorInfo.cpp - the constructor and the slot-1 size function of the info record CResourceCollectorInfo (vtable 0x005D73A8,
   object 0x00793F20). Both are rebuilt from the original code: the constructor 0x004A8DA0, the size function
   0x004A8DC0. */
#include "game/info/CResourceCollectorInfo.hpp"

game::info::CResourceCollectorInfo game::info::CResourceCollectorInfo::s_instance;

namespace game::info {

/* 0x004A8DA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CResourceCollectorInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8DC0 (virtual slot 1 of CResourceCollectorInfo, thiscall with no arguments; ret): the record size, 0x18. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CResourceCollectorInfo_GetSize(game::info::CResourceCollectorInfo *self) {
    (void)self;
    return game::info::CResourceCollectorInfo::kSize;
}

/* Hook entry of the constructor 0x004A8DA0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CResourceCollectorInfo_Construct() {
    game::info::CResourceCollectorInfo::Instance().Construct();
}
