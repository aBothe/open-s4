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

alignas(4) uint8_t game::info::CPortGoodsTradeBarInfo::s_storage[game::info::CPortGoodsTradeBarInfo::kSize];

namespace game::info {

/* 0x004A94B0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CPortGoodsTradeBarInfo::CPortGoodsTradeBarInfo() {
    firstDword = 0;
}

void CPortGoodsTradeBarInfo::ConstructInstance() {
    new (&Instance()) CPortGoodsTradeBarInfo();
}

} /* namespace game::info */

/* 0x004A94D0 (virtual slot 1 of CPortGoodsTradeBarInfo, thiscall with no arguments; ret): the record size, 0x3C. The object
   (ECX) is not used. */
