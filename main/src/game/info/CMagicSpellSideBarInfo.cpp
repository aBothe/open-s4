/* game/info/CMagicSpellSideBarInfo.cpp - the constructor and the slot 1 size function of CMagicSpellSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CMagicSpellSideBarInfo.hpp"

namespace game::info {

/* 0x004a9330 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74b0 at +0. */
void CMagicSpellSideBarInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007941ac], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9350 (virtual slot 1 of CMagicSpellSideBarInfo, thiscall, ret 0): mov eax, 0x88; ret. */
uint32_t CC_THISCALL S4R_CMagicSpellSideBarInfo_GetSize(game::info::CMagicSpellSideBarInfo *self) {
    (void)self;
    return game::info::CMagicSpellSideBarInfo::kSize;
}

void CC_THISCALL S4R_CMagicSpellSideBarInfo_Construct(game::info::CMagicSpellSideBarInfo *self) { self->Construct(); }
