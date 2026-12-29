/**
 * @file CVehicleLoadInfo.cpp
 * @brief CVehicleLoadInfo (namespace game::info; info record at 0x00794290, vtable 0x005D742C, size 0x104)
 * @details
 *   `src/game/info/CVehicleLoadInfo.cpp` (with `CVehicleLoadInfo.hpp`)
 *   the constructor 0x004A9060 (`Construct`, hooked) and the slot-1 size function 0x004A9080 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CVehicleLoadInfo.cpp - the constructor and the slot-1 size function of the info record CVehicleLoadInfo (vtable 0x005D742C,
   object 0x00794290). Both are rebuilt from the original code: the constructor 0x004A9060, the size function
   0x004A9080. */
#include "game/info/CVehicleLoadInfo.hpp"

game::info::CVehicleLoadInfo game::info::CVehicleLoadInfo::s_instance;

namespace game::info {

/* 0x004A9060 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CVehicleLoadInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9080 (virtual slot 1 of CVehicleLoadInfo, thiscall with no arguments; ret): the record size, 0x104. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CVehicleLoadInfo_GetSize(game::info::CVehicleLoadInfo *self) {
    (void)self;
    return game::info::CVehicleLoadInfo::kSize;
}

/* Hook entry of the constructor 0x004A9060: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CVehicleLoadInfo_Construct() {
    game::info::CVehicleLoadInfo::Instance().Construct();
}
