/* game/info/CAddVehicleBarInfo.cpp - the constructor and the slot 1 size function of CAddVehicleBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CAddVehicleBarInfo.hpp"

namespace game::info {

/* 0x004a9570 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d751c at +0. */
void CAddVehicleBarInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007945c4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9590 (virtual slot 1 of CAddVehicleBarInfo, thiscall, ret 0): mov eax, 0x14; ret. */
uint32_t CC_THISCALL S4R_CAddVehicleBarInfo_GetSize(game::info::CAddVehicleBarInfo *self) {
    (void)self;
    return game::info::CAddVehicleBarInfo::kSize;
}

void CC_THISCALL S4R_CAddVehicleBarInfo_Construct(game::info::CAddVehicleBarInfo *self) { self->Construct(); }
