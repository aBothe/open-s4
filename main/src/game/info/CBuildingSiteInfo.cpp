/* game/info/CBuildingSiteInfo.cpp - the constructor and the slot 1 size function of CBuildingSiteInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CBuildingSiteInfo.hpp"

namespace game::info {

/* 0x004a8d60 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d739c at +0. */
void CBuildingSiteInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x00794af4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8d80 (virtual slot 1 of CBuildingSiteInfo, thiscall, ret 0): mov eax, 0x24; ret. */
uint32_t CC_THISCALL S4R_CBuildingSiteInfo_GetSize(game::info::CBuildingSiteInfo *self) {
    (void)self;
    return game::info::CBuildingSiteInfo::kSize;
}

void CC_THISCALL S4R_CBuildingSiteInfo_Construct(game::info::CBuildingSiteInfo *self) { self->Construct(); }
