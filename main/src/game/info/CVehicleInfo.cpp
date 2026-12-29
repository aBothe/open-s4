/**
 * @file CVehicleInfo.cpp
 * @brief CVehicleInfo (namespace game::info; info record at 0x00794058, vtable 0x005D7420, size 0x20)
 * @details
 *   `src/game/info/CVehicleInfo.cpp` (with `CVehicleInfo.hpp`)
 *   the constructor 0x004A9020 (`Construct`, hooked) and the slot-1 size function 0x004A9040 (`GetSize`, hooked); the readers (CInputProcessor::SendEvent260AndRegister, CInputProcessor::DispatchSelectedKind, 0x554920, 0x555CA0, 0x557C60, 0x559150, 0x55A4B0); of these, the ones written as symbols are rebuilt.
 */

/* game/info/CVehicleInfo.cpp - the constructor and the slot-1 size function of the info record CVehicleInfo (vtable 0x005D7420,
   object 0x00794058). Both are rebuilt from the original code: the constructor 0x004A9020, the size function
   0x004A9040. */
#include "game/info/CVehicleInfo.hpp"

game::info::CVehicleInfo game::info::CVehicleInfo::s_instance;

namespace game::info {

/* 0x004A9020 (no arguments; ret): the constructor. Original order: clear +0x04, then the vtable store at +0x00. */
void CVehicleInfo::Construct() {
    firstDword = 0;
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
}

} /* namespace game::info */

/* 0x004A9040 (virtual slot 1 of CVehicleInfo, thiscall with no arguments; ret): the record size, 0x20. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CVehicleInfo_GetSize(game::info::CVehicleInfo *self) {
    (void)self;
    return game::info::CVehicleInfo::kSize;
}

/* Hook entry of the constructor 0x004A9020: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CVehicleInfo_Construct() {
    game::info::CVehicleInfo::Instance().Construct();
}
