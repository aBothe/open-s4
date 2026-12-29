/**
 * @file CGroupSideBarInfo.cpp
 * @brief CGroupSideBarInfo
 * @details
 *   group side bar entry (0x794B58, 0x2C bytes): constructor 0x4A9370, size 0x4A9390 rebuilt. Registered by 0x4ACCB0 (command function 0x475090, not rebuilt). NOT RUN.
 */

/* game/info/CGroupSideBarInfo.cpp - the constructor and the slot 1 size function of CGroupSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CGroupSideBarInfo.hpp"

alignas(4) uint8_t game::info::CGroupSideBarInfo::s_storage[game::info::CGroupSideBarInfo::kSize];

namespace game::info {

/* 0x004a9370 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74bc at +0. */
CGroupSideBarInfo::CGroupSideBarInfo() {
    kind = 0;  /* +0x04: mov [0x00794b5c], 0 */
}

void CGroupSideBarInfo::ConstructInstance() {
    new (&Instance()) CGroupSideBarInfo();
}

} /* namespace game::info */

