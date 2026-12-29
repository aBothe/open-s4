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

alignas(4) uint8_t game::info::CPortGoodsOutBarInfo::s_storage[game::info::CPortGoodsOutBarInfo::kSize];

namespace game::info {

/* 0x004A9470 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CPortGoodsOutBarInfo::CPortGoodsOutBarInfo() {
    firstDword = 0;
}

void CPortGoodsOutBarInfo::ConstructInstance() {
    new (&Instance()) CPortGoodsOutBarInfo();
}

} /* namespace game::info */

/* 0x004A9490 (virtual slot 1 of CPortGoodsOutBarInfo, thiscall with no arguments; ret): the record size, 0x34. The object
   (ECX) is not used. */
