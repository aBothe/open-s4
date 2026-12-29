/**
 * @file CBuildingInfoEx.cpp
 * @brief CBuildingInfoEx
 * @details
 *   building info record, extended (0x794648, 0x14 bytes): constructor 0x4A8D20, size 0x4A8D40 rebuilt. Its address is the data word of five events (0x41EAE4, 0x42FC0E, 0x431056, 0x437A46, 0x439247, not rebuilt). NOT RUN.
 */

/* game/info/CBuildingInfoEx.cpp - the constructor and the slot 1 size function of CBuildingInfoEx (RTTI); the vtable and the object are in the header. */
#include "game/info/CBuildingInfoEx.hpp"

alignas(4) uint8_t game::info::CBuildingInfoEx::s_storage[game::info::CBuildingInfoEx::kSize];

namespace game::info {

/* 0x004a8d20 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7390 at +0. */
CBuildingInfoEx::CBuildingInfoEx() {
    kind = 0;  /* +0x04: mov [0x0079464c], 0 */
}

void CBuildingInfoEx::ConstructInstance() {
    new (&Instance()) CBuildingInfoEx();
}

} /* namespace game::info */

