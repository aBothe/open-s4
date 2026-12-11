/* game/info/CEyeCatcherBarInfo.cpp - the constructor and the slot 1 size function of CEyeCatcherBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CEyeCatcherBarInfo.hpp"

namespace game::info {

/* 0x004a94f0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7504 at +0. */
void CEyeCatcherBarInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007943e4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9510 (virtual slot 1 of CEyeCatcherBarInfo, thiscall, ret 0): mov eax, 0xc8; ret. */
uint32_t CC_THISCALL S4R_CEyeCatcherBarInfo_GetSize(game::info::CEyeCatcherBarInfo *self) {
    (void)self;
    return game::info::CEyeCatcherBarInfo::kSize;
}

void CC_THISCALL S4R_CEyeCatcherBarInfo_Construct(game::info::CEyeCatcherBarInfo *self) { self->Construct(); }
