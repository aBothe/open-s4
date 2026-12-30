/**
 * @file SBuildingMenu.cpp
 * @brief SBuildingMenu (RTTI struct, vtable 0x5D7444): the slot 1 size function
 * @details
 *   0x004A9100 (virtual slot 1, thiscall, ret 0): mov eax, 0xAC; ret. The size is the constant 0xAC (172 bytes) and the object is
 *   not read. Checked: the disassembly to the ret and the vtable entry (the COL 0x608590 names the struct ".?AUSBuildingMenu@@").
 *   Not seen to run in the game.
 */

/* game/info/SBuildingMenu.cpp - the slot 1 size function of SBuildingMenu (0x4A9100); the vtable and the struct are in the header. */
#include "game/info/SBuildingMenu.hpp"

alignas(4) uint8_t game::info::SBuildingMenu::s_storage[game::info::SBuildingMenu::kSize];

namespace game::info {

/* 0x004A90E0 (no arguments; ret): the constructor. */
SBuildingMenu::SBuildingMenu()
{
    firstDword = 0;
}

void SBuildingMenu::ConstructInstance()
{
    new (&Instance()) SBuildingMenu();
}

/* 0x004a9100 (virtual slot 1 of SBuildingMenu, thiscall, ret 0): mov eax, 0xAC; ret. */
uint32_t SBuildingMenu::GetSize()
{
    return kSize;
}

} /* namespace game::info */

/* Hook entry of the constructor 0x004A90E0: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_SBuildingMenu_Construct()
{
    game::info::SBuildingMenu::ConstructInstance();
}

uint32_t CC_THISCALL S4R_SBuildingMenu_GetSize(game::info::SBuildingMenu *self)
{
    return self->GetSize();
}
