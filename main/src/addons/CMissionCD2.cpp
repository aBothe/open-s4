/**
 * @file CMissionCD2.cpp
 * @brief CMissionCD2
 * @details
 *   CMissionCD2 (CMissionCD2.hpp): Mission CD 2 ("Die Neue Welt"), detected by the files FILES_MISSIONCD2 and the
 */

/* CMissionCD2.cpp - CMissionCD2 (CMissionCD2.hpp): Mission CD 2 ("Die Neue Welt"), detected by the files FILES_MISSIONCD2 and the registry key Extra3 */
#include "s4.h"
#include "addons/CMissionCD2.hpp"
#include "addons/IExtraCD.hpp"

using addons::CMissionCD2;
using addons::IExtraCD;

/* NULL-terminated file list in the game's data section */
#define FILES_MISSIONCD2 ((const char *const *)0x006546AC)
#define SCREEN_MISSIONCD2 0x28 /* MD2 and MD3 use the same id */

/* 0x4e3d70 */
IExtraCD *CC_CDECL S4R_NewMissionCD2() { return new CMissionCD2; }

bool CMissionCD2::Detect() { return DetectExtra(FILES_MISSIONCD2, "Extra3", "MissionCD2"); } /* 0x4e4550 */

/* 0x4e45a0 */
void CMissionCD2::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetMD2Startscreens.dat", SCREEN_MISSIONCD2, true, false, a, b);
}

bool CC_THISCALL S4R_MissionCD2_Detect(CMissionCD2 *self) { return self->CMissionCD2::Detect(); }
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(CMissionCD2 *self, int a, int b) { self->CMissionCD2::ShowStartScreen(a, b); }
