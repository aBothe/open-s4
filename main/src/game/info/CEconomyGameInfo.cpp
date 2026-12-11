/* game/info/CEconomyGameInfo.cpp - the constructor and the slot 1 size function of CEconomyGameInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CEconomyGameInfo.hpp"

namespace game::info {

/* 0x004a92b0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7498 at +0. */
void CEconomyGameInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007949b4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a92d0 (virtual slot 1 of CEconomyGameInfo, thiscall, ret 0): mov eax, 0x5c; ret. */
uint32_t CC_THISCALL S4R_CEconomyGameInfo_GetSize(game::info::CEconomyGameInfo *self) {
    (void)self;
    return game::info::CEconomyGameInfo::kSize;
}

void CC_THISCALL S4R_CEconomyGameInfo_Construct(game::info::CEconomyGameInfo *self) { self->Construct(); }
