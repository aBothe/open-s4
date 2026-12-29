/**
 * @file CBuildingInfoEx.cpp
 * @brief CBuildingInfoEx
 * @details
 *   building info record, extended (0x794648, 0x14 bytes): constructor 0x4A8D20, size 0x4A8D40 rebuilt. Its address is the data word of five events (0x41EAE4, 0x42FC0E, 0x431056, 0x437A46, 0x439247, not rebuilt). NOT RUN.
 */

/* game/info/CBuildingInfoEx.cpp - the constructor and the slot 1 size function of CBuildingInfoEx (RTTI); the vtable and the object are in the header. */
#include "game/info/CBuildingInfoEx.hpp"

game::info::CBuildingInfoEx game::info::CBuildingInfoEx::s_instance;

namespace game::info {

/* 0x004a8d20 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7390 at +0. */
void CBuildingInfoEx::Construct() {
    kind = 0;  /* +0x04: mov [0x0079464c], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8d40 (virtual slot 1 of CBuildingInfoEx, thiscall, ret 0): mov eax, 0x14; ret. */
uint32_t CC_THISCALL S4R_CBuildingInfoEx_GetSize(game::info::CBuildingInfoEx *self) {
    (void)self;
    return game::info::CBuildingInfoEx::kSize;
}

void S4R_CBuildingInfoEx_Construct(void) { game::info::CBuildingInfoEx::Instance().Construct(); }
