/**
 * @file CBuildingSiteInfo.cpp
 * @brief CBuildingSiteInfo
 * @details
 *   building site info record (0x794AF0, 0x24 bytes): constructor 0x4A8D60, size 0x4A8D80 rebuilt. Its address is the data word of an event at 0x42D8BA. NOT RUN.
 */

/* game/info/CBuildingSiteInfo.cpp - the constructor and the slot 1 size function of CBuildingSiteInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CBuildingSiteInfo.hpp"

alignas(4) uint8_t game::info::CBuildingSiteInfo::s_storage[game::info::CBuildingSiteInfo::kSize];

namespace game::info {

/* 0x004a8d60 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d739c at +0. */
CBuildingSiteInfo::CBuildingSiteInfo() {
    kind = 0;  /* +0x04: mov [0x00794af4], 0 */
}

void CBuildingSiteInfo::ConstructInstance() {
    new (&Instance()) CBuildingSiteInfo();
}

} /* namespace game::info */

