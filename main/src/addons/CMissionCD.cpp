/**
 * @file CMissionCD.cpp
 * @brief CMissionCD
 * @details
 *   CMissionCD (CMissionCD.hpp): Mission CD, detected by the files FILES_MISSIONCD and the registry key Extra1
 */

/* CMissionCD.cpp - CMissionCD (CMissionCD.hpp): Mission CD, detected by the files FILES_MISSIONCD and the registry key Extra1 */
#include "s4.h"
#include "addons/CMissionCD.hpp"
#include "addons/IExtraCD.hpp"

using addons::CMissionCD;
using addons::IExtraCD;

/* NULL-terminated file list in the game's data section */
#define FILES_MISSIONCD ((const char *const *)0x00654650)
#define SCREEN_MISSIONCD  0x12

/* 0x4e3c70 */
IExtraCD *CC_CDECL S4R_NewMissionCD() { return new CMissionCD; }

bool CMissionCD::Detect() { return DetectExtra(FILES_MISSIONCD, "Extra1", "MissionCD"); } /* 0x4e4430 */

/* 0x4e4480 */
void CMissionCD::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetMDStartscreens.dat", SCREEN_MISSIONCD, true, false, a, b);
}

bool CC_THISCALL S4R_MissionCD_Detect(CMissionCD *self) { return self->CMissionCD::Detect(); }
void CC_THISCALL S4R_MissionCD_ShowStartScreen(CMissionCD *self, int a, int b) { self->CMissionCD::ShowStartScreen(a, b); }
