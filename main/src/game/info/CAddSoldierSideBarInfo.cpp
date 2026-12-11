/* game/info/CAddSoldierSideBarInfo.cpp - the constructor and the slot 1 size function of CAddSoldierSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CAddSoldierSideBarInfo.hpp"

namespace game::info {

/* 0x004a93b0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74c8 at +0. */
void CAddSoldierSideBarInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007940f4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a93d0 (virtual slot 1 of CAddSoldierSideBarInfo, thiscall, ret 0): mov eax, 0x18; ret. */
uint32_t CC_THISCALL S4R_CAddSoldierSideBarInfo_GetSize(game::info::CAddSoldierSideBarInfo *self) {
    (void)self;
    return game::info::CAddSoldierSideBarInfo::kSize;
}

void CC_THISCALL S4R_CAddSoldierSideBarInfo_Construct(game::info::CAddSoldierSideBarInfo *self) { self->Construct(); }
