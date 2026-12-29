/**
 * @file CEyeCatcherBarInfo.cpp
 * @brief CEyeCatcherBarInfo
 * @details
 *   eye catcher bar (0x7943E0, 0xC8 bytes; twelve 16-byte entries from +8): constructor 0x4A94F0, size 0x4A9510 rebuilt. Filled by 0x426990 (not rebuilt, called from 0x4ACF00). NOT RUN.
 */

/* game/info/CEyeCatcherBarInfo.cpp - the constructor and the slot 1 size function of CEyeCatcherBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CEyeCatcherBarInfo.hpp"

alignas(4) uint8_t game::info::CEyeCatcherBarInfo::s_storage[game::info::CEyeCatcherBarInfo::kSize];

namespace game::info {

/* 0x004a94f0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7504 at +0. */
CEyeCatcherBarInfo::CEyeCatcherBarInfo() {
    kind = 0;  /* +0x04: mov [0x007943e4], 0 */
}

void CEyeCatcherBarInfo::ConstructInstance() {
    new (&Instance()) CEyeCatcherBarInfo();
}

} /* namespace game::info */

