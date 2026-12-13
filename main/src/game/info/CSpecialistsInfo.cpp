/**
 * @file CSpecialistsInfo.cpp
 * @brief CSpecialistsInfo (namespace game::info; info record at 0x00794550, vtable 0x005D7414, size 0x44)
 * @details
 *   `src/game/info/CSpecialistsInfo.cpp` (with `CSpecialistsInfo.hpp`)
 *   the constructor 0x004A8FE0 (`Construct`, hooked) and the slot-1 size function 0x004A9000 (`GetSize`, hooked); the readers (FUN_004b0320) stay original.
 */

/* game/info/CSpecialistsInfo.cpp - the constructor and the slot-1 size function of the info record CSpecialistsInfo (vtable 0x005D7414,
   object 0x00794550). Both are rebuilt from the original code: the constructor 0x004A8FE0, the size function
   0x004A9000. */
#include "game/info/CSpecialistsInfo.hpp"

namespace game::info {

/* 0x004A8FE0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CSpecialistsInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9000 (virtual slot 1 of CSpecialistsInfo, thiscall with no arguments; ret): the record size, 0x44. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CSpecialistsInfo_GetSize(game::info::CSpecialistsInfo *self) {
    (void)self;
    return game::info::CSpecialistsInfo::kSize;
}

/* Hook entry of the constructor 0x004A8FE0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CSpecialistsInfo_Construct() {
    game::info::CSpecialistsInfo::Instance().Construct();
}
