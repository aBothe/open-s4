/* game/GuiRefreshUnits.cpp - GUI refresh functions of the in-game panels 0x28 and 0x2A (see GuiRefreshUnits.hpp). The GUI engine is
   GuiEngine2 (IGuiEngine); the texts come from CTextManager. The ferry load info is game::info::CFerryLoadInfo (at 0x7945D8). */
#include "game/info/CVehicleInfo.hpp"
#include "msvc6.h"
#include "game/GuiRefreshUnits.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/info/CFerryLoadInfo.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"
#include "util/BoundedText.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {
// BEGIN GENERATED FROM S4_Main.exe (pefile, tools not in repo)
/* 0x5F9EF0: the controls of ferry values 0..4 (ShowFerryLabels(0, 5, ...)) */
const int32_t kFerryLabelControlsFirst[5] = {
    0x02DB, 0x02DC, 0x02DD, 0x02DE, 0x02DF,
};
/* 0x5F9EC8: the controls of ferry values 5..9 (ShowFerryLabels(5, 5, ...)) */
const int32_t kFerryLabelControlsSecond[5] = {
    0x02E0, 0x02E1, 0x02E2, 0x02E3, 0x02E7,
};
/* 0x5F9F18: the controls of ferry values 10..11 (ShowFerryLabels(10, 2, ...)) */
const int32_t kFerryLabelControlsThird[2] = {
    0x02E4, 0x02E5,
};
// END GENERATED FROM S4_Main.exe

/* the ferry values of dialog 0x2A: count values from index first, each shown as "%u" on its control (controls[i] is the control
   of value first + i; the tables are generated above). */
void ShowFerryLabels(int first, int count, const int32_t *controls)
{
    const uint32_t *const values = game::info::CFerryLoadInfo::Instance().values;
    char buf[0x100];
    for (int i = 0; i < count; ++i) {
        util::FormatText(buf, game::GuiStrings::PercentU(), values[first + i]);
        engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog2A, controls[i], buf);
    }
}

} /* namespace */

/* 0x528650 (cdecl, no arguments; ret 0): the in-game labels of dialog 0x2A. Nothing when the GUI engine does not exist. The text 0x507
   goes to control 0x2CB; the text manager is not checked (as the original). */
void CC_CDECL S4R_RefreshDialog2ALabels(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;
    resources::CTextManager *const texts = resources::CTextManager::Current();
    engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog2A, 0x2CB, texts->GetText(0x507));
    ShowFerryLabels(0, 5, kFerryLabelControlsFirst);
    ShowFerryLabels(5, 5, kFerryLabelControlsSecond);
    ShowFerryLabels(10, 2, kFerryLabelControlsThird);
}

/* 0x52F130 (cdecl, no arguments; ret 0): the three rows of dialog 0x28. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog28Rows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    gui->EnableControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineEscort), false);
    gui->EnableControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineUnload), false);
    gui->EnableControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineLoad), false);
    const ::game::info::CVehicleInfo::Row *const records = ::game::info::CVehicleInfo::Instance().rows;
    for (int i = 0; i < 3; ++i) {
        const int32_t kind = records[i].kind;
        const int32_t value = records[i].count;
        int32_t textCtrl = 0;
        switch (kind) {
        case 1:
            if (value > 0)
                gui->EnableControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineEscort), true);
            textCtrl = 0x6DE;
            break;
        case 2:
            if (value > 0)
                gui->EnableControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineUnload), true);
            textCtrl = 0x6DF;
            break;
        case 4:
            if (value > 0)
                gui->EnableControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineLoad), true);
            gui->SetControlVisibility(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineCrush), value == 1);
            textCtrl = 0x6DD;
            break;
        default:
            continue;
        }
        char buf[0x100];
        util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(value));
        gui->SetText(engine::GuiDialog::Dialog28, textCtrl, buf);
    }
    /* the pending select flag (0xA094F1) selects control 0x6E1 and is cleared */
    if (PendingSelectFlag() != 0) {
        gui->SelectControl(engine::GuiDialog::Dialog28, ControlWord(GuiButton::WarMachineSidebarGroups), true);
        PendingSelectFlag() = 0;
    }
}
