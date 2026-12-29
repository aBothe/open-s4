/**
 * @file CAddVehicleBarInfo.cpp
 * @brief CAddVehicleBarInfo
 * @details
 *   side bar entry 'add vehicle' (0x7945C0, 0x14 bytes): constructor 0x4A9570, size 0x4A9590 rebuilt. Registered by 0x4AD000 (thunk 0x426AB0 to 0x443A40, CWorkshopBuildingRole::FillVehicleBarInfo). NOT RUN.
 */

/* game/info/CAddVehicleBarInfo.cpp - the constructor and the slot 1 size function of CAddVehicleBarInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CAddVehicleBarInfo.hpp"

alignas(4) uint8_t game::info::CAddVehicleBarInfo::s_storage[game::info::CAddVehicleBarInfo::kSize];

namespace game::info {

/* 0x004a9570 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d751c at +0. */
CAddVehicleBarInfo::CAddVehicleBarInfo() {
    kind = 0;  /* +0x04: mov [0x007945c4], 0 */
}

void CAddVehicleBarInfo::ConstructInstance() {
    new (&Instance()) CAddVehicleBarInfo();
}

} /* namespace game::info */

