/* game/GuiRefreshDialog20.cpp - GUI refresh of dialog 0x20 (see GuiRefreshDialog20.hpp). The dwords and bytes at 0x793F78..0x793FA4 lie in
   the range of CFreeCarrierInfo (0x793F70, 0x38 bytes); that record's owner is not confirmed, so the values carry only their offsets. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog20.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"

namespace {

/* the dialog of the controls */
constexpr int32_t kDialog20 = 0x20;

/* 0x661724 = "+%d" (read-only data): a value of 0 and above, with the plus sign */
const char *SignedPlusFormat() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00661724)); }

/* the value dwords of the range; the names are not known */
int32_t Value(uintptr_t address) { return GAME_VAR(int32_t, address); }

/* the flag bytes of the range (0x793F8C, 0x793F9C, 0x793FA4); the names are not known */
bool Flag(uintptr_t address) { return GAME_VAR(uint8_t, address) != 0; }

/* the text of the control with the format and the value (wsprintf into the 0x34-byte frame buffer of the original) */
void SetValueText(engine::IGuiEngine *gui, int32_t ctrl, const char *format, int32_t value)
{
    char text[0x34];
    winapi::user32::wsprintfA(text, format, value);
    gui->SetText(kDialog20, ctrl, text);
}

/* the control is shown, then its text is "%u" */
void ShowUnsigned(engine::IGuiEngine *gui, int32_t ctrl, int32_t value)
{
    gui->SetControlVisibility(kDialog20, ctrl, true);
    SetValueText(gui, ctrl, game::GuiStrings::PercentU(), value);
}

/* the control is shown, then its text is "+%d" for 0 and above and "%d" below 0 */
void ShowSigned(engine::IGuiEngine *gui, int32_t ctrl, int32_t value)
{
    gui->SetControlVisibility(kDialog20, ctrl, true);
    SetValueText(gui, ctrl, value >= 0 ? SignedPlusFormat() : game::GuiStrings::PercentD(), value);
}

/* the text is "%d" only; the visibility is not changed */
void SetPlainText(engine::IGuiEngine *gui, int32_t ctrl, int32_t value)
{
    SetValueText(gui, ctrl, game::GuiStrings::PercentD(), value);
}

/* a value above 0 shows the control with "%u", otherwise the control is hidden */
void ShowCountOrHide(engine::IGuiEngine *gui, int32_t ctrl, int32_t value)
{
    if (value > 0)
        ShowUnsigned(gui, ctrl, value);
    else
        gui->SetControlVisibility(kDialog20, ctrl, false);
}

} /* namespace */

/* 0x55CE70 (cdecl, no arguments; ret 0): the steps follow the original's order. The last call is SetImages, whose bool result is left in
   eax as the original does; no caller reads it (the panel dispatcher ignores the result of the refresh calls). */
void CC_CDECL S4R_RefreshDialog20Values(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    const bool enable = Flag(EXE_ADDRESS(0x00793FA4));
    for (int32_t ctrl = 0x2F3; ctrl <= 0x2F7; ++ctrl)
        gui->EnableControl(kDialog20, ctrl, enable);
    ShowCountOrHide(gui, 0x2F0, Value(EXE_ADDRESS(0x00793F80)));
    ShowUnsigned(gui, 0x2FA, Value(EXE_ADDRESS(0x00793F84)));
    ShowSigned(gui, 0x304, Value(EXE_ADDRESS(0x00793F88)));
    SetPlainText(gui, 0x307, Value(EXE_ADDRESS(0x00793F90)));
    ShowUnsigned(gui, 0x2FB, Value(EXE_ADDRESS(0x00793F94)));
    ShowSigned(gui, 0x305, Value(EXE_ADDRESS(0x00793F98)));
    SetPlainText(gui, 0x306, Value(EXE_ADDRESS(0x00793FA0)));
    ShowCountOrHide(gui, 0x2FE, Value(EXE_ADDRESS(0x00793F78)));
    ShowCountOrHide(gui, 0x2FF, Value(EXE_ADDRESS(0x00793F7C)));
    gui->SetImages(kDialog20, 0x2F1, Flag(EXE_ADDRESS(0x00793F9C)) ? 0x1BB : 0x1F6, 0);
    gui->SetImages(kDialog20, 0x2F2, Flag(EXE_ADDRESS(0x00793F8C)) ? 0x1B5 : 0x1F4, 0);
}
