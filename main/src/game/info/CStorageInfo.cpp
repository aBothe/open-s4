/* game/info/CStorageInfo.cpp - the constructor and the slot-1 size function of the info record CStorageInfo (vtable 0x005D73D8,
   object 0x00794598). Both are rebuilt from the original code: the constructor 0x004A8EA0, the size function
   0x004A8EC0. */
#include "game/info/CStorageInfo.hpp"

namespace game::info {

/* 0x004A8EA0 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CStorageInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8EC0 (virtual slot 1 of CStorageInfo, thiscall with no arguments; ret): the record size, 0x28. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CStorageInfo_GetSize(game::info::CStorageInfo *self) {
    (void)self;
    return game::info::CStorageInfo::kSize;
}

/* Hook entry of the constructor 0x004A8EA0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CStorageInfo_Construct() {
    game::info::CStorageInfo::Instance().Construct();
}
