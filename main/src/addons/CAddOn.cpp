/**
 * @file CAddOn.cpp
 * @brief CAddOn
 * @details
 *   CAddOn (CAddOn.hpp): Add-On (Trojans), detected by the files FILES_ADDON and the registry key Extra2
 */

/* CAddOn.cpp - CAddOn (CAddOn.hpp): Add-On (Trojans), detected by the files FILES_ADDON and the registry key Extra2 */
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "addons/IExtraCD.hpp"

using addons::CAddOn;
using addons::IExtraCD;

/* NULL-terminated file list in the game's data section */
#define FILES_ADDON ((const char *const *)0x00654668)
#define SCREEN_ADDON      0x1C

/* 0x4e3cf0 */
IExtraCD *CC_CDECL S4R_NewAddOn() { return new CAddOn; }

bool CAddOn::Detect() { return DetectExtra(FILES_ADDON, "Extra2", "AddOn"); } /* 0x4e44d0 */

/* 0x4e4520 */
void CAddOn::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetAOStartscreens.dat", SCREEN_ADDON, false, true, a, b);
}

bool CC_THISCALL S4R_AddOn_Detect(CAddOn *self) { return self->CAddOn::Detect(); }
void CC_THISCALL S4R_AddOn_ShowStartScreen(CAddOn *self, int a, int b) { self->CAddOn::ShowStartScreen(a, b); }
