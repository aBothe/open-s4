/* game/info/CFreeCarrierInfo.cpp - the constructor and the slot 1 size function of CFreeCarrierInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CFreeCarrierInfo.hpp"

namespace game::info {

/* 0x004a91a0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7468 at +0. */
void CFreeCarrierInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x00793f74], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a91c0 (virtual slot 1 of CFreeCarrierInfo, thiscall, ret 0): mov eax, 0x38; ret. */
uint32_t CC_THISCALL S4R_CFreeCarrierInfo_GetSize(game::info::CFreeCarrierInfo *self) {
    (void)self;
    return game::info::CFreeCarrierInfo::kSize;
}

void CC_THISCALL S4R_CFreeCarrierInfo_Construct(game::info::CFreeCarrierInfo *self) { self->Construct(); }
