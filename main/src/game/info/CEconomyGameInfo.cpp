/**
 * @file CEconomyGameInfo.cpp
 * @brief CEconomyGameInfo
 * @details
 *   economy totals (0x7949B0, 0x5C bytes): constructor 0x4A92B0, size 0x4A92D0 rebuilt; the totals are filled by 0x4BA690 (not rebuilt; it calls Reset, writes +4 = 0x24 and seven 12-byte rows from +8). Called from 0x4AACA0. NOT RUN.
 */

/* game/info/CEconomyGameInfo.cpp - the constructor and the slot 1 size function of CEconomyGameInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CEconomyGameInfo.hpp"

alignas(4) uint8_t game::info::CEconomyGameInfo::s_storage[game::info::CEconomyGameInfo::kSize];

namespace game::info {

/* 0x004a92b0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7498 at +0. */
CEconomyGameInfo::CEconomyGameInfo() {
    kind = 0;  /* +0x04: mov [0x007949b4], 0 */
}

void CEconomyGameInfo::ConstructInstance() {
    new (&Instance()) CEconomyGameInfo();
}

} /* namespace game::info */

