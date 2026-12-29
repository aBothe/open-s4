/**
 * @file CAddToolSideBarInfo.cpp
 * @brief CAddToolSideBarInfo
 * @details
 *   side bar entry 'add tool' (0x794A10, 0x10 bytes): constructor 0x4A93F0, size 0x4A9410 rebuilt. Registered by 0x4ACD70 (thunk 0x4268F0 to 0x436E20, not rebuilt). NOT RUN.
 */

/* game/info/CAddToolSideBarInfo.cpp - the constructor and the slot 1 size function of CAddToolSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CAddToolSideBarInfo.hpp"

game::info::CAddToolSideBarInfo game::info::CAddToolSideBarInfo::s_instance;

namespace game::info {

/* 0x004a93f0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74d4 at +0. */
void CAddToolSideBarInfo::Construct() {
    kind = 0;  /* +0x04: mov [0x00794a14], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9410 (virtual slot 1 of CAddToolSideBarInfo, thiscall, ret 0): mov eax, 0x10; ret. */
uint32_t CC_THISCALL S4R_CAddToolSideBarInfo_GetSize(game::info::CAddToolSideBarInfo *self) {
    (void)self;
    return game::info::CAddToolSideBarInfo::kSize;
}

void S4R_CAddToolSideBarInfo_Construct(void) { game::info::CAddToolSideBarInfo::Instance().Construct(); }
