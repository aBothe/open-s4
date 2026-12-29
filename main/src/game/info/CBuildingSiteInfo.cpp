/**
 * @file CBuildingSiteInfo.cpp
 * @brief CBuildingSiteInfo
 * @details
 *   building site info record (0x794AF0, 0x24 bytes): constructor 0x4A8D60, size 0x4A8D80 rebuilt. Its address is the data word of an event at 0x42D8BA. NOT RUN.
 */

/* game/info/CBuildingSiteInfo.cpp - the constructor and the slot 1 size function of CBuildingSiteInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CBuildingSiteInfo.hpp"

game::info::CBuildingSiteInfo game::info::CBuildingSiteInfo::s_instance;

namespace game::info {

/* 0x004a8d60 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d739c at +0. */
void CBuildingSiteInfo::Construct() {
    kind = 0;  /* +0x04: mov [0x00794af4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8d80 (virtual slot 1 of CBuildingSiteInfo, thiscall, ret 0): mov eax, 0x24; ret. */
uint32_t CC_THISCALL S4R_CBuildingSiteInfo_GetSize(game::info::CBuildingSiteInfo *self) {
    (void)self;
    return game::info::CBuildingSiteInfo::kSize;
}

void S4R_CBuildingSiteInfo_Construct(void) { game::info::CBuildingSiteInfo::Instance().Construct(); }
