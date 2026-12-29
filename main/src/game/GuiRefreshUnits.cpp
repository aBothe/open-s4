/* game/GuiRefreshUnits.cpp - GUI refresh functions of the in-game panels 0x28 and 0x2A (see GuiRefreshUnits.hpp). The GUI engine is
   GuiEngine2 (IGuiEngine); the texts come from CTextManager. The ferry load info is game::info::CFerryLoadInfo (at 0x7945D8). */
#include "game/info/CVehicleInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshUnits.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/info/CFerryLoadInfo.hpp"
#include "resources/CTextManager.hpp"
#include "Win32Imports.h"

namespace {

/* the row records of dialog 0x28 (0x794060): three pairs of dwords, (kind, value), 8 bytes each */
int32_t *Dialog28Records() { return reinterpret_cast<int32_t *>((reinterpret_cast<uintptr_t>(&::game::info::CVehicleInfo::s_instance) + 0x8u)); }

/* the ferry values of dialog 0x2A: count values from index first, each shown as "%u" on the control of its table entry. The table
   (0x5F9EF0, 0x5F9EC8 or 0x5F9F18) has one 8-byte entry per value: the control is the first dword of the entry. */
void ShowFerryLabels(int first, int count, uintptr_t table)
{
    const uint32_t *const values = game::info::CFerryLoadInfo::Instance().values;
    const int32_t *const controls = reinterpret_cast<const int32_t *>(table);
    char buf[0x100];
    for (int i = 0; i < count; ++i) {
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), values[first + i]);
        engine::IGuiEngine::Current()->SetText(0x2A, controls[2 * i], buf);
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
    engine::IGuiEngine::Current()->SetText(0x2A, 0x2CB, texts->GetText(0x507));
    ShowFerryLabels(0, 5, 0x005F9EF0u);
    ShowFerryLabels(5, 5, 0x005F9EC8u);
    ShowFerryLabels(10, 2, 0x005F9F18u);
}

/* 0x52F130 (cdecl, no arguments; ret 0): the three rows of dialog 0x28. Nothing when the GUI engine does not exist. */
void CC_CDECL S4R_RefreshDialog28Rows(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    gui->EnableControl(0x28, 0x6E2, false);
    gui->EnableControl(0x28, 0x6E3, false);
    gui->EnableControl(0x28, 0x6E4, false);
    const int32_t *const records = Dialog28Records();
    for (int i = 0; i < 3; ++i) {
        const int32_t kind = records[2 * i];
        const int32_t value = records[2 * i + 1];
        int32_t textCtrl = 0;
        switch (kind) {
        case 1:
            if (value > 0)
                gui->EnableControl(0x28, 0x6E2, true);
            textCtrl = 0x6DE;
            break;
        case 2:
            if (value > 0)
                gui->EnableControl(0x28, 0x6E3, true);
            textCtrl = 0x6DF;
            break;
        case 4:
            if (value > 0)
                gui->EnableControl(0x28, 0x6E4, true);
            gui->SetControlVisibility(0x28, 0x6E5, value == 1);
            textCtrl = 0x6DD;
            break;
        default:
            continue;
        }
        char buf[0x100];
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(value));
        gui->SetText(0x28, textCtrl, buf);
    }
    /* the pending select flag (0xA094F1) selects control 0x6E1 and is cleared */
    if (PendingSelectFlag() != 0) {
        gui->SelectControl(0x28, 0x6E1, true);
        PendingSelectFlag() = 0;
    }
}
