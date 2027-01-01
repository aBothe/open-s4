/* game/GuiRefreshDialog20.cpp - GUI refresh of dialog 0x20 (see GuiRefreshDialog20.hpp). The dwords and bytes at 0x793F78..0x793FA4 lie in
   the range of CFreeCarrierInfo (0x793F70, 0x38 bytes); that record's owner is not confirmed, so the values carry only their offsets. */
#include "game/info/CFreeCarrierInfo.hpp"
#include "msvc6.h"
#include "game/GuiRefreshDialog20.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"
#include "engine/GuiDialog.hpp"
#include "util/BoundedText.hpp"

namespace {

/* the dialog of the controls */
constexpr engine::GuiDialog kDialog20 = engine::GuiDialog::Dialog20;

/* 0x661724 = "+%d" (read-only data): a value of 0 and above, with the plus sign */
const char *SignedPlusFormat() { return "+%d"; }

/* the value dwords of the range; the names are not known */

/* the flag bytes of the range (0x793F8C, 0x793F9C, 0x793FA4); the names are not known */

/* the text of the control with the format and the value (wsprintf into the 0x34-byte frame buffer of the original) */
void SetValueText(engine::IGuiEngine *gui, int32_t ctrl, const char *format, int32_t value)
{
    char text[0x34];
    util::FormatText(text, format, value);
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
    const bool enable = (::game::info::CFreeCarrierInfo::Instance().flag34 != 0);
    for (int32_t ctrl = 0x2F3; ctrl <= 0x2F7; ++ctrl)
        gui->EnableControl(kDialog20, ctrl, enable);
    ShowCountOrHide(gui, 0x2F0, ::game::info::CFreeCarrierInfo::Instance().value10);
    ShowUnsigned(gui, 0x2FA, ::game::info::CFreeCarrierInfo::Instance().value14);
    ShowSigned(gui, 0x304, ::game::info::CFreeCarrierInfo::Instance().value18);
    SetPlainText(gui, 0x307, ::game::info::CFreeCarrierInfo::Instance().value20);
    ShowUnsigned(gui, 0x2FB, ::game::info::CFreeCarrierInfo::Instance().value24);
    ShowSigned(gui, 0x305, ::game::info::CFreeCarrierInfo::Instance().value28);
    SetPlainText(gui, 0x306, ::game::info::CFreeCarrierInfo::Instance().value30);
    ShowCountOrHide(gui, 0x2FE, ::game::info::CFreeCarrierInfo::Instance().value08);
    ShowCountOrHide(gui, 0x2FF, ::game::info::CFreeCarrierInfo::Instance().value0C);
    gui->SetImages(kDialog20, 0x2F1, (::game::info::CFreeCarrierInfo::Instance().flag2C != 0) ? 0x1BB : 0x1F6, 0);
    gui->SetImages(kDialog20, 0x2F2, (::game::info::CFreeCarrierInfo::Instance().flag1C != 0) ? 0x1B5 : 0x1F4, 0);
}
