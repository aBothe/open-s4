/**
 * @file CStorageInfo.cpp
 * @brief CStorageInfo (namespace game::info; info record at 0x00794598, vtable 0x005D73D8, size 0x28)
 * @details
 *   `src/game/info/CStorageInfo.cpp` (with `CStorageInfo.hpp`)
 *   the constructor 0x004A8EA0 (`Construct`, hooked) and the slot-1 size function 0x004A8EC0 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CStorageInfo.cpp - the constructor and the slot-1 size function of the info record CStorageInfo (vtable 0x005D73D8,
   object 0x00794598). Both are rebuilt from the original code: the constructor 0x004A8EA0, the size function
   0x004A8EC0. */
#include "game/info/CStorageInfo.hpp"

alignas(4) uint8_t game::info::CStorageInfo::s_storage[game::info::CStorageInfo::kSize];

namespace game::info {

/* 0x004A8EA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
CStorageInfo::CStorageInfo() {
    firstDword = 0;
}

void CStorageInfo::ConstructInstance() {
    new (&Instance()) CStorageInfo();
}

} /* namespace game::info */

/* 0x004A8EC0 (virtual slot 1 of CStorageInfo, thiscall with no arguments; ret): the record size, 0x28. The object
   (ECX) is not used. */
