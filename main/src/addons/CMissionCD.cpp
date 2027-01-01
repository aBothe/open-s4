/**
 * @file CMissionCD.cpp
 * @brief CMissionCD
 * @details
 *   CMissionCD (CMissionCD.hpp): Mission CD, detected by the files FILES_MISSIONCD
 */

/* CMissionCD.cpp - CMissionCD (CMissionCD.hpp): Mission CD, detected by the files FILES_MISSIONCD */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "addons/CMissionCD.hpp"
#include "addons/IExtraCD.hpp"
#include "engine/GuiDialog.hpp"

using addons::CMissionCD;
using addons::IExtraCD;

/* the files that must all exist */
static const char *const FILES_MISSIONCD[] = {
    "Gfx\\18.gfx",
    "Gfx\\18.gil",
    "Gfx\\18.pa5",
    "Gfx\\18.pa6",
    "Gfx\\18.pil",
    nullptr,
};
#define SCREEN_MISSIONCD  0x12

/* 0x4e3c70 */
IExtraCD *CMissionCD::Create()
{
    current = new CMissionCD;
    return current;
}

IExtraCD *CC_CDECL S4R_NewMissionCD() { return CMissionCD::Create(); }

bool CMissionCD::Detect() { return DetectExtra(FILES_MISSIONCD, "MissionCD"); } /* 0x4e4430 */

/* 0x4e4480 */
void CMissionCD::ShowStartScreen(engine::GuiDialog a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetMDStartscreens.dat", SCREEN_MISSIONCD, true, false, a, b);
}

bool CC_THISCALL S4R_MissionCD_Detect(CMissionCD *self) { return self->CMissionCD::Detect(); }
void CC_THISCALL S4R_MissionCD_ShowStartScreen(CMissionCD *self, engine::GuiDialog a, int b) { self->CMissionCD::ShowStartScreen(a, b); }

/* 0x4e3cc0 (slot 0; thiscall, one stack argument; ret 4): the same listing as CExtraCD's deleting destructor (0x4e3e90):
 * the body (the original's 0x4e3ce0, a jump to 0x4e3eb0), then operator delete when bit 0 of flags is set; returns this */
void *CC_THISCALL S4R_MissionCD_DeletingDestructor(CMissionCD *self, uint8_t flags)
{
    void *r = self->CExtraCD::DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4e3f30 (CExtraCD::Reset, the base function that the add-ons inherit; thiscall, no argument; ret 0). Kept here because
 * CExtraCD.cpp is not this class's file: the body is CExtraCD's own, called non-virtually. */
void CC_THISCALL S4R_MissionCD_ExtraCDReset(addons::CExtraCD *self)
{
    self->CExtraCD::Reset();
    S4R_NO_TAIL_JUMP();
}
