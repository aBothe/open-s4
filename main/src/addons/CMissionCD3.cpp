/**
 * @file CMissionCD3.cpp
 * @brief CMissionCD3
 * @details
 *   CMissionCD3 (CMissionCD3.hpp): Mission CD 3, detected by the files FILES_MISSIONCD3
 */

/* CMissionCD3.cpp - CMissionCD3 (CMissionCD3.hpp): Mission CD 3, detected by the files FILES_MISSIONCD3 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "addons/CMissionCD3.hpp"
#include "addons/IExtraCD.hpp"

using addons::CMissionCD3;
using addons::IExtraCD;

/* the files that must all exist */
static const char *const FILES_MISSIONCD3[] = {
    "Gfx\\40.gfx",
    "Gfx\\40.gil",
    "Gfx\\40.pa5",
    "Gfx\\40.pa6",
    "Gfx\\40.pil",
    "Gfx\\41.gh5",
    "Gfx\\41.gh6",
    "Gfx\\41.gl5",
    "Gfx\\41.gl6",
    nullptr,
};
#define SCREEN_MISSIONCD2 0x28 /* MD2 and MD3 use the same id */
#define GUI_SET_MISSIONCD3 "Menu\\GuiSetXMD3Startscreens.dat"

/* 0x4e3df0 */
IExtraCD *CMissionCD3::Create()
{
    current = new CMissionCD3;
    GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B58)) = current;
    return current;
}

IExtraCD *CC_CDECL S4R_NewMissionCD3() { return CMissionCD3::Create(); }

/* 0x4e45f0. The file list is the same as MD2's; the original told the two apart by the registry key, which the rebuild
 * does not read, so the GUI set of the MD3 menus is required too */
bool CMissionCD3::Detect() { return DetectExtra(FILES_MISSIONCD3, "MissionCD3", GUI_SET_MISSIONCD3); }

/* 0x4e4640 */
void CMissionCD3::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf(GUI_SET_MISSIONCD3, SCREEN_MISSIONCD2, true, false, a, b);
}

bool CC_THISCALL S4R_MissionCD3_Detect(CMissionCD3 *self) { return self->CMissionCD3::Detect(); }
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(CMissionCD3 *self, int a, int b) { self->CMissionCD3::ShowStartScreen(a, b); }

/* 0x4e3e40 (slot 0; thiscall, one stack argument; ret 4): the same listing as CExtraCD's deleting destructor (0x4e3e90):
 * the body (the original's 0x4e3e60, a jump to 0x4e3eb0), then operator delete when bit 0 of flags is set; returns this */
void *CC_THISCALL S4R_MissionCD3_DeletingDestructor(CMissionCD3 *self, uint8_t flags)
{
    void *r = self->CExtraCD::DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
