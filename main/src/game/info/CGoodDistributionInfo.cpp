/**
 * @file CGoodDistributionInfo.cpp
 * @brief CGoodDistributionInfo
 * @details
 *   good distribution info (0x794398, 0x44 bytes): constructor 0x4A9260 (reached from the stub 0x4A9250; leaves eax 0, which the rebuild does not) and size 0x4A9290 rebuilt. Field +0x3C is written by 0x4AB5E0 (not rebuilt). NOT RUN.
 */

/* game/info/CGoodDistributionInfo.cpp - the constructor and the slot 1 size function of CGoodDistributionInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CGoodDistributionInfo.hpp"

alignas(4) uint8_t game::info::CGoodDistributionInfo::s_storage[game::info::CGoodDistributionInfo::kSize];

namespace game::info {

/* 0x004a9260 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d748c at +0. */
CGoodDistributionInfo::CGoodDistributionInfo() {
    value40 = 0xFFFFFFFF;  /* +0x40: mov [0x7943D8], -1 */
    kind = 0;           /* +0x04: mov [0x79439C], eax (eax = 0) */
    flag38 = 0;            /* +0x38: mov [0x7943D0], al (al = 0) */
}

void CGoodDistributionInfo::ConstructInstance() {
    new (&Instance()) CGoodDistributionInfo();
}

} /* namespace game::info */

