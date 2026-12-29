/**
 * @file CBarracksInfo.cpp
 * @brief CBarracksInfo
 * @details
 *   barracks info record (0x794230, 0x20 bytes): constructor 0x4A8F20, size 0x4A8F40 rebuilt. Its address is the data word of an event built near 0x41E361. NOT RUN.
 */

/* game/info/CBarracksInfo.cpp - the constructor and the slot 1 size function of CBarracksInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CBarracksInfo.hpp"

game::info::CBarracksInfo game::info::CBarracksInfo::s_instance;

namespace game::info {

/* 0x004a8f20 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d73f0 at +0. */
void CBarracksInfo::Construct() {
    kind = 0;  /* +0x04: mov [0x00794234], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8f40 (virtual slot 1 of CBarracksInfo, thiscall, ret 0): mov eax, 0x20; ret. */
uint32_t CC_THISCALL S4R_CBarracksInfo_GetSize(game::info::CBarracksInfo *self) {
    (void)self;
    return game::info::CBarracksInfo::kSize;
}

void S4R_CBarracksInfo_Construct(void) { game::info::CBarracksInfo::Instance().Construct(); }
