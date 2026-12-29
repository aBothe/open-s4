/**
 * @file CMagicSpellSideBarInfo.cpp
 * @brief CMagicSpellSideBarInfo
 * @details
 *   magic spell side bar entry (0x7941A8, 0x88 bytes): constructor 0x4A9330, size 0x4A9350 rebuilt. Registered by 0x4ACCE0 (command function 0x4750B0, not rebuilt). NOT RUN.
 */

/* game/info/CMagicSpellSideBarInfo.cpp - the constructor and the slot 1 size function of CMagicSpellSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CMagicSpellSideBarInfo.hpp"

alignas(4) uint8_t game::info::CMagicSpellSideBarInfo::s_storage[game::info::CMagicSpellSideBarInfo::kSize];

namespace game::info {

/* 0x004a9330 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74b0 at +0. */
CMagicSpellSideBarInfo::CMagicSpellSideBarInfo() {
    kind = 0;  /* +0x04: mov [0x007941ac], 0 */
}

void CMagicSpellSideBarInfo::ConstructInstance() {
    new (&Instance()) CMagicSpellSideBarInfo();
}

} /* namespace game::info */

