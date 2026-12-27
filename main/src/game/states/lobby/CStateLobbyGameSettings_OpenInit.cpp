/* game/states/lobby/CStateLobbyGameSettings_OpenInit.cpp - CStateLobbyGameSettings::OpenDialogInit (0x53A2C0; cdecl, no
 * arguments; ret 0): the init of the network game settings dialog. Message 0 of the dialog procedure
 * (LobbyGameSettingsDialogProc.cpp) runs it first, then the redraw (0x5394C0, RedrawDialog: rebuilt and hooked, called by address).
 *
 * It sets the click gate (0xA15860) to 1 and the selected slot (0x661518) to -1. Then, when the text manager (0xA32A3C)
 * exists: the texts of the controls 0x863..0x867, 0x86A and 0x8C4; when the byte 0x7B7672 is 0, every pair of slot
 * controls of the slot table (0x5FDD30, CStateLobbyGameSettings::SlotRecord) is disabled; the slot numbers 1..8 go on the
 * labels of the same table; the line list (0xA0BB90) gets the four records of the controls 0x8C0..0x8C3 of the dialog, is
 * reset and is shown from its top; then the edit properties of 0x869, the user logo image (0x7B7698) on 0x8D0 and the
 * selection of 0x8C4 (byte 0x7B76C2) are set.
 *
 * Unnamed globals (accessors below, with their addresses): 0xA15860 (the click gate), 0x661518 (the selected slot),
 * 0x7B7672, 0x7B7698 and 0x7B76C2. The original leaves the extra dword of the CLineList records unset (stack garbage);
 * the port stores 0 there. FillControl writes that dword before it reads it, so the value never matters.
 */
#include "s4.h"
#include "Win32Imports.h"
#include "engine/IGuiEngine.hpp"
#include "game/CLineList.hpp"
#include "game/GuiStrings.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefresh.hpp"

namespace game::states::lobby {

namespace {

constexpr int kSlotCount = 8;         /* the slot records (labels and pairs) */
constexpr int kLineControlCount = 4;  /* the line list's controls 0x8C0..0x8C3 */

/* the globals of the init (names not known; the dialog procedure file names the rest) */
int32_t &UserLogoImage() { return GAME_VAR(int32_t, 0x007B7698); }
uint8_t &SelectFlag76C2() { return GAME_VAR(uint8_t, 0x007B76C2); }

} // namespace

/* 0x53A2C0 (see the file comment) */
void CC_CDECL CStateLobbyGameSettings::OpenDialogInit()
{
    ::game::states::lobby::CStateLobbyGameSettings::ClickGate() = 1;
    ::game::states::lobby::CStateLobbyGameSettings::SelectedSlot() = -1;
    ::resources::CTextManager *text = ::resources::CTextManager::Current();
    if (text == nullptr)
        return;

    const int32_t dialog = ::GuiRefresh::SettingsPageDialog();
    ::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current();
    gui->SetText(dialog, 0x863, text->GetText(0x7E6));
    gui->SetText(dialog, 0x864, text->GetText(0x7E4));
    gui->SetText(dialog, 0x865, text->GetText(0x7E7));
    gui->SetText(dialog, 0x866, text->GetText(0x7E2));
    gui->SetText(dialog, 0x867, text->GetText(0x7E5));
    gui->SetText(dialog, 0x86A, text->GetText(0x7E3));
    gui->SetText(dialog, 0x8C4, text->GetText(0x810));

    const SlotRecord *slots = SlotTable();
    if (::game::states::lobby::CStateLobbyGameSettings::SkipFlag7672() == 0) {
        for (int i = 0; i < kSlotCount; i++) {
            gui->EnableControl(dialog, slots[i].pairFirst, false);
            gui->EnableControl(dialog, slots[i].pairSecond, false);
        }
    }

    for (int i = 0; i < kSlotCount; i++) {
        char number[16];
        winapi::user32::wsprintfA(number, ::game::GuiStrings::PercentU(), i + 1);
        gui->SetText(dialog, slots[i].label, number);
    }

    ::game::CLineList::Control records[kLineControlCount];
    for (int i = 0; i < kLineControlCount; i++) {
        records[i].dlg = dialog;
        records[i].ctrl = 0x8C0 + i;
        records[i].extra = 0; /* the original leaves stack garbage here; FillControl writes it before it reads it */
    }
    ::game::CLineList &list = ::game::CLineList::Shared();
    list.SetControls(kLineControlCount, records);
    list.Reset();
    list.SetTop(0);

    gui->SetEditProperties(dialog, 0x869, 0x60, engine::guiengine::EditFlags::AllChars);
    gui->SetUserLogoImage(dialog, 0x8D0, UserLogoImage());
    gui->SelectControl(dialog, 0x8C4, SelectFlag76C2() != 0);
}

} // namespace game::states::lobby
