/**
 * @file CAddSoldierSideBarInfo.cpp
 * @brief CAddSoldierSideBarInfo
 * @details
 *   the info record of the side bar entry 'add soldier' (RTTI, fixed object 0x7940F0, 0x18 bytes): constructor 0x4A93B0 and slot 1 size 0x4A93D0 (0x18) rebuilt; the vtable 0x5D74C8 is the game's. Registered as a logic command target by 0x4ACD20 (thunk 0x4268D0 passes the record to 0x41E0B0, rebuilt as game::info::SideBarRecordFill41E0B0, unverified). Constructor runs at start-up (static initializer table); the size is read only through Reset. NOT RUN.
 */

/* game/info/CAddSoldierSideBarInfo.cpp - the constructor and the slot 1 size function of CAddSoldierSideBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CAddSoldierSideBarInfo.hpp"

alignas(4) uint8_t game::info::CAddSoldierSideBarInfo::s_storage[game::info::CAddSoldierSideBarInfo::kSize];

namespace game::info {

/* 0x004a93b0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d74c8 at +0. */
CAddSoldierSideBarInfo::CAddSoldierSideBarInfo() {
    kind = 0;  /* +0x04: mov [0x007940f4], 0 */
}

void CAddSoldierSideBarInfo::ConstructInstance() {
    new (&Instance()) CAddSoldierSideBarInfo();
}

} /* namespace game::info */

