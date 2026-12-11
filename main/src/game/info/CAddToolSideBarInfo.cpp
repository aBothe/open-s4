/* game/info/CAddToolSideBarInfo.cpp - the constructor and the slot 1 size function of CAddToolSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CAddToolSideBarInfo.hpp"

namespace game::info {

/* 0x004a93f0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74d4 at +0. */
void CAddToolSideBarInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x00794a14], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9410 (virtual slot 1 of CAddToolSideBarInfo, thiscall, ret 0): mov eax, 0x10; ret. */
uint32_t CC_THISCALL S4R_CAddToolSideBarInfo_GetSize(game::info::CAddToolSideBarInfo *self) {
    (void)self;
    return game::info::CAddToolSideBarInfo::kSize;
}

void CC_THISCALL S4R_CAddToolSideBarInfo_Construct(game::info::CAddToolSideBarInfo *self) { self->Construct(); }
