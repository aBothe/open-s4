/**
 * @file CGoodsStatisticInfo.cpp
 * @brief CGoodsStatisticInfo
 * @details
 *   goods statistic info (0x7946C0, 0x164 bytes): constructor 0x4A91E0, size 0x4A9200 rebuilt. Registered by 0x4AB5A0 (command function 0x4A1760, not rebuilt). NOT RUN.
 */

/* game/info/CGoodsStatisticInfo.cpp - the constructor and the slot 1 size function of CGoodsStatisticInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CGoodsStatisticInfo.hpp"

namespace game::info {

/* 0x004a91e0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7474 at +0. */
void CGoodsStatisticInfo::Construct() {
    field04 = 0;  /* +0x04: mov [0x007946c4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9200 (virtual slot 1 of CGoodsStatisticInfo, thiscall, ret 0): mov eax, 0x164; ret. */
uint32_t CC_THISCALL S4R_CGoodsStatisticInfo_GetSize(game::info::CGoodsStatisticInfo *self) {
    (void)self;
    return game::info::CGoodsStatisticInfo::kSize;
}

void S4R_CGoodsStatisticInfo_Construct(void) { game::info::CGoodsStatisticInfo::Instance().Construct(); }
