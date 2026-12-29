/**
 * @file CVehicleProductionInfo.cpp
 * @brief CVehicleProductionInfo (namespace game::info; info record at 0x00794698, vtable 0x005D73FC, size 0x28)
 * @details
 *   `src/game/info/CVehicleProductionInfo.cpp` (with `CVehicleProductionInfo.hpp`)
 *   the constructor 0x004A8F60 (`Construct`, hooked) and the slot-1 size function 0x004A8F80 (`GetSize`, hooked); the readers (unnamed code) stay original.
 */

/* game/info/CVehicleProductionInfo.cpp - the constructor and the slot-1 size function of the info record CVehicleProductionInfo (vtable 0x005D73FC,
   object 0x00794698). Both are rebuilt from the original code: the constructor 0x004A8F60, the size function
   0x004A8F80. */
#include "game/info/CVehicleProductionInfo.hpp"

game::info::CVehicleProductionInfo game::info::CVehicleProductionInfo::s_instance;

namespace game::info {

/* 0x004A8F60 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CVehicleProductionInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A8F80 (virtual slot 1 of CVehicleProductionInfo, thiscall with no arguments; ret): the record size, 0x28. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CVehicleProductionInfo_GetSize(game::info::CVehicleProductionInfo *self) {
    (void)self;
    return game::info::CVehicleProductionInfo::kSize;
}

/* Hook entry of the constructor 0x004A8F60: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CVehicleProductionInfo_Construct() {
    game::info::CVehicleProductionInfo::Instance().Construct();
}
