/* game/info/CBuildingInfoEx.cpp - the constructor and the slot 1 size function of CBuildingInfoEx (RTTI); the vtable and the object are in the header. */
#include "game/info/CBuildingInfoEx.hpp"

namespace game::info {

/* 0x004a8d20 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7390 at +0. */
void CBuildingInfoEx::Construct() {
    field04 = 0;  /* +0x04: mov [0x0079464c], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8d40 (virtual slot 1 of CBuildingInfoEx, thiscall, ret 0): mov eax, 0x14; ret. */
uint32_t CC_THISCALL S4R_CBuildingInfoEx_GetSize(game::info::CBuildingInfoEx *self) {
    (void)self;
    return game::info::CBuildingInfoEx::kSize;
}

void CC_THISCALL S4R_CBuildingInfoEx_Construct(game::info::CBuildingInfoEx *self) { self->Construct(); }
