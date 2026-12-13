/**
 * @file CMissionCD3.cpp
 * @brief CMissionCD3
 * @details
 *   CMissionCD3 (CMissionCD3.hpp): Mission CD 3, detected by the files FILES_MISSIONCD3 and the registry key Extra
 */

/* CMissionCD3.cpp - CMissionCD3 (CMissionCD3.hpp): Mission CD 3, detected by the files FILES_MISSIONCD3 and the registry key Extra4 */
#include "s4.h"
#include "addons/CMissionCD3.hpp"
#include "addons/IExtraCD.hpp"

using addons::CMissionCD3;
using addons::IExtraCD;

/* NULL-terminated file list in the game's data section */
#define FILES_MISSIONCD3 ((const char *const *)0x006546D4)
#define SCREEN_MISSIONCD2 0x28 /* MD2 and MD3 use the same id */

/* 0x4e3df0 */
IExtraCD *CC_CDECL S4R_NewMissionCD3() { return new CMissionCD3; }

bool CMissionCD3::Detect() { return DetectExtra(FILES_MISSIONCD3, "Extra4", "MissionCD3"); } /* 0x4e45f0 */

/* 0x4e4640 */
void CMissionCD3::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetXMD3Startscreens.dat", SCREEN_MISSIONCD2, true, false, a, b);
}

bool CC_THISCALL S4R_MissionCD3_Detect(CMissionCD3 *self) { return self->CMissionCD3::Detect(); }
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(CMissionCD3 *self, int a, int b) { self->CMissionCD3::ShowStartScreen(a, b); }
