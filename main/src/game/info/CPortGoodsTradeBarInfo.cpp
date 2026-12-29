/**
 * @file CPortGoodsTradeBarInfo.cpp
 * @brief CPortGoodsTradeBarInfo (namespace game::info; info record at 0x00794B18, vtable 0x005D74F8, size 0x3C)
 * @details
 *   `src/game/info/CPortGoodsTradeBarInfo.cpp` (with `CPortGoodsTradeBarInfo.hpp`)
 *   the constructor 0x004A94B0 (`Construct`, hooked) and the slot-1 size function 0x004A94D0 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CPortGoodsTradeBarInfo.cpp - the constructor and the slot-1 size function of the info record CPortGoodsTradeBarInfo (vtable 0x005D74F8,
   object 0x00794B18). Both are rebuilt from the original code: the constructor 0x004A94B0, the size function
   0x004A94D0. */
#include "game/info/CPortGoodsTradeBarInfo.hpp"

game::info::CPortGoodsTradeBarInfo game::info::CPortGoodsTradeBarInfo::s_instance;

namespace game::info {

/* 0x004A94B0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CPortGoodsTradeBarInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A94D0 (virtual slot 1 of CPortGoodsTradeBarInfo, thiscall with no arguments; ret): the record size, 0x3C. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CPortGoodsTradeBarInfo_GetSize(game::info::CPortGoodsTradeBarInfo *self) {
    (void)self;
    return game::info::CPortGoodsTradeBarInfo::kSize;
}

/* Hook entry of the constructor 0x004A94B0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CPortGoodsTradeBarInfo_Construct() {
    game::info::CPortGoodsTradeBarInfo::Instance().Construct();
}
