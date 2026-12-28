/**
 * @file CAddOn.cpp
 * @brief CAddOn
 * @details
 *   CAddOn (CAddOn.hpp): Add-On (Trojans), detected by the files FILES_ADDON
 */

/* CAddOn.cpp - CAddOn (CAddOn.hpp): Add-On (Trojans), detected by the files FILES_ADDON */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "addons/CAddOn.hpp"
#include "addons/IExtraCD.hpp"

using addons::CAddOn;
using addons::IExtraCD;

/* the files that must all exist */
static const char *const FILES_ADDON[] = {
    "Gfx\\18.gfx",
    "Gfx\\18.gil",
    "Gfx\\18.pa5",
    "Gfx\\18.pa6",
    "Gfx\\18.pil",
    "Gfx\\28.gfx",
    "Gfx\\28.gil",
    "Gfx\\28.pa5",
    "Gfx\\28.pa6",
    "Gfx\\28.pil",
    "Gfx\\14.gfx",
    "Gfx\\24.gfx",
    "Gfx\\34.gfx",
    "Gfx\\39.gfx",
    "Gfx\\36.gfx",
    "Gfx\\37.gfx",
    nullptr,
};
#define SCREEN_ADDON      0x1C

/* 0x4e3cf0 */
IExtraCD *CAddOn::Create()
{
    current = new CAddOn;
    GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B50)) = current;
    return current;
}

IExtraCD *CC_CDECL S4R_NewAddOn() { return CAddOn::Create(); }

bool CAddOn::Detect() { return DetectExtra(FILES_ADDON, "AddOn"); } /* 0x4e44d0 */

/* 0x4e4520 */
void CAddOn::ShowStartScreen(int a, int b)
{
    ShowStartScreenOf("Menu\\GuiSetAOStartscreens.dat", SCREEN_ADDON, false, true, a, b);
}

bool CC_THISCALL S4R_AddOn_Detect(CAddOn *self) { return self->CAddOn::Detect(); }
void CC_THISCALL S4R_AddOn_ShowStartScreen(CAddOn *self, int a, int b) { self->CAddOn::ShowStartScreen(a, b); }

/* 0x4e3d40 (slot 0; thiscall, one stack argument; ret 4): the same listing as CExtraCD's deleting destructor (0x4e3e90):
 * the body (the original's 0x4e3d60, a jump to 0x4e3eb0), then operator delete when bit 0 of flags is set; returns this */
void *CC_THISCALL S4R_AddOn_DeletingDestructor(CAddOn *self, uint8_t flags)
{
    void *r = self->CExtraCD::DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
