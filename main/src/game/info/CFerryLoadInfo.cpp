/**
 * @file CFerryLoadInfo.cpp
 * @brief CFerryLoadInfo
 * @details
 *   ferry load info (0x7945D8, 0x38 bytes): constructor 0x4A90A0, size 0x4A90C0 rebuilt. Its twelve dwords (+8..+0x37) are read by the label loops of 0x528650 (not rebuilt). NOT RUN.
 */

/* game/info/CFerryLoadInfo.cpp - the constructor and the slot 1 size function of CFerryLoadInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CFerryLoadInfo.hpp"

alignas(4) uint8_t game::info::CFerryLoadInfo::s_storage[game::info::CFerryLoadInfo::kSize];

namespace game::info {

/* 0x004a90a0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7438 at +0. */
CFerryLoadInfo::CFerryLoadInfo() {
    kind = 0;  /* +0x04: mov [0x007945dc], 0 */
}

void CFerryLoadInfo::ConstructInstance() {
    new (&Instance()) CFerryLoadInfo();
}

} /* namespace game::info */

