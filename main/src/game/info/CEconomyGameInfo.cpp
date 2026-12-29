/**
 * @file CEconomyGameInfo.cpp
 * @brief CEconomyGameInfo
 * @details
 *   economy totals (0x7949B0, 0x5C bytes): constructor 0x4A92B0, size 0x4A92D0 rebuilt; the totals are filled by 0x4BA690 (not rebuilt; it calls Reset, writes +4 = 0x24 and seven 12-byte rows from +8). Called from 0x4AACA0. NOT RUN.
 */

/* game/info/CEconomyGameInfo.cpp - the constructor and the slot 1 size function of CEconomyGameInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CEconomyGameInfo.hpp"

game::info::CEconomyGameInfo game::info::CEconomyGameInfo::s_instance;

namespace game::info {

/* 0x004a92b0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7498 at +0. */
void CEconomyGameInfo::Construct() {
    kind = 0;  /* +0x04: mov [0x007949b4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a92d0 (virtual slot 1 of CEconomyGameInfo, thiscall, ret 0): mov eax, 0x5c; ret. */
uint32_t CC_THISCALL S4R_CEconomyGameInfo_GetSize(game::info::CEconomyGameInfo *self) {
    (void)self;
    return game::info::CEconomyGameInfo::kSize;
}

void S4R_CEconomyGameInfo_Construct(void) { game::info::CEconomyGameInfo::Instance().Construct(); }
