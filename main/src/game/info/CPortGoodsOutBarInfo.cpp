/**
 * @file CPortGoodsOutBarInfo.cpp
 * @brief CPortGoodsOutBarInfo (namespace game::info; info record at 0x00793F38, vtable 0x005D74EC, size 0x34)
 * @details
 *   `src/game/info/CPortGoodsOutBarInfo.cpp` (with `CPortGoodsOutBarInfo.hpp`)
 *   the constructor 0x004A9470 (`Construct`, hooked) and the slot-1 size function 0x004A9490 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CPortGoodsOutBarInfo.cpp - the constructor and the slot-1 size function of the info record CPortGoodsOutBarInfo (vtable 0x005D74EC,
   object 0x00793F38). Both are rebuilt from the original code: the constructor 0x004A9470, the size function
   0x004A9490. */
#include "game/info/CPortGoodsOutBarInfo.hpp"

game::info::CPortGoodsOutBarInfo game::info::CPortGoodsOutBarInfo::s_instance;

namespace game::info {

/* 0x004A9470 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CPortGoodsOutBarInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9490 (virtual slot 1 of CPortGoodsOutBarInfo, thiscall with no arguments; ret): the record size, 0x34. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CPortGoodsOutBarInfo_GetSize(game::info::CPortGoodsOutBarInfo *self) {
    (void)self;
    return game::info::CPortGoodsOutBarInfo::kSize;
}

/* Hook entry of the constructor 0x004A9470: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CPortGoodsOutBarInfo_Construct() {
    game::info::CPortGoodsOutBarInfo::Instance().Construct();
}
