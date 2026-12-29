/**
 * @file CPortInfo.cpp
 * @brief CPortInfo (namespace game::info; info record at 0x00794660, vtable 0x005D73CC, size 0x34)
 * @details
 *   `src/game/info/CPortInfo.cpp` (with `CPortInfo.hpp`)
 *   the constructor 0x004A8E60 (`Construct`, hooked) and the slot-1 size function 0x004A8E80 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CPortInfo.cpp - the constructor and the slot-1 size function of the info record CPortInfo (vtable 0x005D73CC,
   object 0x00794660). Both are rebuilt from the original code: the constructor 0x004A8E60, the size function
   0x004A8E80. */
#include "game/info/CPortInfo.hpp"

alignas(4) uint8_t game::info::CPortInfo::s_storage[game::info::CPortInfo::kSize];

namespace game::info {

/* 0x004A8E60 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CPortInfo::CPortInfo() {
    firstDword = 0;
}

void CPortInfo::ConstructInstance() {
    new (&Instance()) CPortInfo();
}

} /* namespace game::info */

/* 0x004A8E80 (virtual slot 1 of CPortInfo, thiscall with no arguments; ret): the record size, 0x34. The object
   (ECX) is not used. */
