/**
 * @file CExtendedMenuInfo.cpp
 * @brief CExtendedMenuInfo
 * @details
 *   statistics of the current player for the extended menu (0x794610, 0x34 bytes): constructor 0x4A92F0, size 0x4A9310 rebuilt. Filled by 0x4BA360 (not rebuilt), which calls Reset through the vtable (slot 0). NOT RUN.
 */

/* game/info/CExtendedMenuInfo.cpp - the constructor and the slot 1 size function of CExtendedMenuInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CExtendedMenuInfo.hpp"

alignas(4) uint8_t game::info::CExtendedMenuInfo::s_storage[game::info::CExtendedMenuInfo::kSize];

namespace game::info {

/* 0x004a92f0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74a4 at +0. */
CExtendedMenuInfo::CExtendedMenuInfo() {
    kind = 0;  /* +0x04: mov [0x00794614], 0 */
}

void CExtendedMenuInfo::ConstructInstance() {
    new (&Instance()) CExtendedMenuInfo();
}

} /* namespace game::info */

