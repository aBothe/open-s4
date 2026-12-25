/* game/GuiRefreshSelectionInfo.cpp - refresh of the selection info panel, dialog 0x14 (0x52CA20, cdecl, no arguments, ret 0; see
   GuiRefreshSelectionInfo.hpp). The globals 0x7944B0 .. 0x7944C0 are written by 0x439AB0 from the selected object (its type word at +0x0C,
   the nibble at +0x20, the bytes of its class at +0x1D and the helpers 0x4261D0, 0x4B72F0 and two virtual calls); the names here are
   guesses from what the refresh reads.
   The original's stack holds one spare zero after the call to 0x5706B0 and after the call to 0x572190. The GUI engine's SetImages takes a
   fourth int after the image: the spare zero is that argument, so the port passes zero. */
#include "s4.h"
#include "game/GuiRefreshSelectionInfo.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"

namespace {

constexpr int32_t kDialog = 0x14;
constexpr int32_t kCtrlTypeText = 0x56E;   /* text of the type (0x571A90) */
constexpr int32_t kCtrlCount = 0x56F;      /* the count 0x7944B8 as "%u" */
constexpr int32_t kCtrlPlus = 0x570;       /* "+n" when the count 0x7944B7 is above 0 */
constexpr int32_t kCtrlTypeImage = 0x572;  /* image of the type (0x5706B0) */
constexpr int32_t kCtrlRowText = 0x575;    /* the text of the row 0x7944BD as "%u" (its absolute value) */
constexpr int32_t kCtrlRowImage = 0x574;   /* image of the row (0x572190) and its tooltip; font by the sign of 0x7944BD */
constexpr int32_t kCtrlCheck = 0x56D;      /* checkbox, selected while 0x7944B4 is 0 */
constexpr int32_t kCtrlState = 0x573;      /* visibility from 0x7944B2 */
constexpr int32_t kCtrlNumber = 0x577;     /* the number 0x7944C0 as "%u" */

/* the text buffer of the original's wsprintf calls (a number and a sign fit easily) */
constexpr int kBufSize = 0x20;

/* the busy flag of the panel refreshes (0xA094F8; the dispatcher clears it before the call; not named elsewhere) */
uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, 0x00A094F8); }

/* the selected object's type (the low byte of its type word, 0x7944B0; signed in the original) */
int32_t SelType() { return GAME_VAR(int8_t, 0x007944B0); }
/* the race (the low nibble of the byte at +0x20, 0x7944B1; signed in the original) */
int32_t SelRace() { return GAME_VAR(int8_t, 0x007944B1); }
/* the visibility of control 0x573 (0x7944B2, a byte copied from the object) */
bool SelStateFlag() { return GAME_VAR(uint8_t, 0x007944B2) != 0; }
/* the visibility of control 0x56D (0x7944B3, always 1 from its writer) */
bool SelCheckVisible() { return GAME_VAR(uint8_t, 0x007944B3) != 0; }
/* the selection of 0x56D is the inverse of this flag (0x7944B4, bit 12 of the dword at +0x14) */
bool SelCheckFlag() { return GAME_VAR(uint8_t, 0x007944B4) != 0; }
/* the count shown as "+n" when above 0 (0x7944B7, from 0x4261D0; signed in the original) */
int32_t SelPlusCount() { return GAME_VAR(int8_t, 0x007944B7); }
/* the count shown as "%u" (0x7944B8, from 0x4261D0; signed in the original) */
int32_t SelCount() { return GAME_VAR(int8_t, 0x007944B8); }
/* the row of the info table, 0 for none (0x7944BC, from a virtual call of the object's class; signed in the original) */
int32_t SelRow() { return GAME_VAR(int8_t, 0x007944BC); }
/* the sign of this value picks the font of the row (0x7944BD, from a virtual call of the object's class; signed in the original) */
int32_t SelRowSign() { return GAME_VAR(int8_t, 0x007944BD); }
/* the number shown on 0x577 (0x7944C0, from 0x4B72F0; a dword) */
uint32_t SelNumber() { return GAME_VAR(uint32_t, 0x007944C0); }

/* the format "+%u" (read-only data; GuiRefreshDialogs.cpp uses the same string) */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

/* 0x5706B0 (cdecl; the caller pops three): the image of the type for the race and the type; the original's third argument is zero */
int32_t TypeImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t)>(0x005706B0u)(race, type, 0);
}

/* 0x571A90 (cdecl; the caller pops two): the text of the type, the race first as in the original */
const char *TypeText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(0x00571A90u)(race, type);
}

/* 0x572190 (cdecl; the caller pops one): the image of the row */
int32_t RowImage(int32_t row)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t)>(0x00572190u)(row);
}

/* the info table at 0x5FB9F8: 20-byte records; the dword at +0 is the tooltip text of the row, the dword at +4 the second text */
int32_t RowTooltip(int32_t row)
{
    return reinterpret_cast<const int32_t *>(0x005FB9F8)[row * 5];
}

int32_t RowTooltip2(int32_t row)
{
    return reinterpret_cast<const int32_t *>(0x005FB9F8)[row * 5 + 1];
}

} /* namespace */

/* 0x52CA20 (see the header) */
void CC_CDECL S4R_RefreshSelectionInfo(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    RefreshBusyFlag() = 1;

    const int32_t race = SelRace();
    const int32_t type = SelType();
    gui->SetImages(kDialog, kCtrlTypeImage, TypeImage(race, type), 0);
    gui->SetText(kDialog, kCtrlTypeText, TypeText(race, type));

    char buf[kBufSize];
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(SelCount()));
    gui->SetText(kDialog, kCtrlCount, buf);

    const int32_t plus = SelPlusCount();
    if (plus > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(plus));
        gui->SetText(kDialog, kCtrlPlus, buf);
        gui->SetControlVisibility(kDialog, kCtrlPlus, true);
    } else {
        gui->SetControlVisibility(kDialog, kCtrlPlus, false);
    }

    const int32_t row = SelRow();
    if (row != 0) {
        const int32_t sign = SelRowSign();
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(sign < 0 ? -sign : sign));
        gui->SetText(kDialog, kCtrlRowText, buf);
        gui->SetImages(kDialog, kCtrlRowImage, RowImage(row), 0);
        gui->SetTooltipID(kDialog, kCtrlRowImage, RowTooltip(row), RowTooltip2(row));
        gui->SetControlVisibility(kDialog, kCtrlRowText, true);
        gui->SetControlVisibility(kDialog, kCtrlRowImage, true);
        if (sign < 0)
            gui->SetFontTemplate(kDialog, kCtrlRowImage, 2);
        else
            gui->SetFontTemplate(kDialog, kCtrlRowText, 1);
    } else {
        gui->SetControlVisibility(kDialog, kCtrlRowText, false);
        gui->SetControlVisibility(kDialog, kCtrlRowImage, false);
    }

    gui->SelectControl(kDialog, kCtrlCheck, !SelCheckFlag());
    gui->SetControlVisibility(kDialog, kCtrlCheck, SelCheckVisible());
    gui->SetControlVisibility(kDialog, kCtrlState, SelStateFlag());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), SelNumber());
    gui->SetText(kDialog, kCtrlNumber, buf);

    RefreshBusyFlag() = 0;
}
