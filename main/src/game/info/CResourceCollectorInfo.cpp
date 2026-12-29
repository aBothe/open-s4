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

alignas(4) uint8_t game::info::CResourceCollectorInfo::s_storage[game::info::CResourceCollectorInfo::kSize];

namespace game::info {

/* 0x004A8DA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CResourceCollectorInfo::CResourceCollectorInfo() {
    firstDword = 0;
}

void CResourceCollectorInfo::ConstructInstance() {
    new (&Instance()) CResourceCollectorInfo();
}

} /* namespace game::info */

/* 0x004A8DC0 (virtual slot 1 of CResourceCollectorInfo, thiscall with no arguments; ret): the record size, 0x18. The object
   (ECX) is not used. */
