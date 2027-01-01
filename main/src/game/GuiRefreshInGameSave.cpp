/* game/GuiRefreshInGameSave.cpp - GUI refresh of the in-game save dialog 0x21 (see GuiRefreshInGameSave.hpp). The chosen save name and
   the network flag are in the save list globals (0x7B65F0: saveName at +0x0C, isNetGame at +0x1C). The rows are refreshed by
   S4R_RefreshInGameSaveRows (GuiRefreshDialogs.cpp). The meaning of the controls 0x391 and 0x39F is not known. */
#include "msvc6.h"
#include "game/GuiRefreshInGameSave.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/CGameType.hpp"
#include "game/savegame/LoadMenuGlobals.hpp"
#include "game/savegame/SaveListGlobals.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog of the in-game save and its controls: the OK button (0x390, enabled when a save is chosen), the name label (0x392,
   with the chosen name) and the two controls 0x391 and 0x39F that the refresh hides */
const engine::GuiDialog kDialog = engine::GuiDialog::Dialog21;
const int kOkButton = ControlWord(GuiButton::SaveMenuSave);
const int kNameLabel = 0x392;
const int kControl391 = ControlWord(GuiButton::SaveMenuDelete);
const int kControl39F = 0x39F;

/* the ten row controls of the in-game save dialog (read-only data of the original at 0x601D98) */
const int kRowCount = 10;
/* 0x601D98: the ten row controls of the save dialog (rows i = 0..9), generated */
const int32_t kRowControls[10] = {
    0x0393, 0x0394, 0x0395, 0x0396, 0x0397, 0x0398, 0x0399, 0x039A, 0x039B, 0x039C,
};
const int32_t *RowControls() { return kRowControls; }

/* the OK button's enable flag in a network game: a game type exists and its flag 67 is clear */
bool OkButtonEnabled()
{
    game::CGameType *const type = game::CGameType::Current();
    return type != nullptr && !type->Flag67();
}

} /* namespace */

/* 0x55E690 (cdecl, no arguments; ret 0): the guard of the original: nothing without the GUI engine, otherwise the body at 0x55E6A0 */
void CC_CDECL S4R_RefreshInGameSaveDialog(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;
    S4R_RefreshInGameSaveDialogBody();
}

/* 0x55E6A0 (cdecl, no arguments; ret 0): the body. The handler at 0x55E880 calls it directly, so it has no GUI null check of its own
   (the original reads the GUI engine without one). Nothing when the text manager does not exist. */
void CC_CDECL S4R_RefreshInGameSaveDialogBody(void)
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();

    game::states::menus::SaveListGlobals &saves = game::states::menus::SaveListGlobals::Instance();
    gui->SetControlVisibility(kDialog, kControl39F, false);
    gui->SetText(kDialog, kNameLabel, engine::IGuiEngine::EmptyText());
    if (!saves.isNetGame)
        saves.saveName.Assign(engine::IGuiEngine::EmptyText());

    gui->EnableControl(kDialog, kOkButton, false);
    gui->SetControlVisibility(kDialog, kControl391, false);
    game::savegame::LoadMenuGlobals::DialogScroll() = 0;
    gui->SetEditProperties(kDialog, kNameLabel, 0x10, engine::guiengine::EditFlags::Name);
    S4R_RefreshInGameSaveRows();

    if (!saves.isNetGame)
        return;

    gui->EnableControl(kDialog, kNameLabel, false);
    gui->SetText(kDialog, kNameLabel, saves.saveName.CStr());
    gui->EnableControl(kDialog, kOkButton, OkButtonEnabled());
    const int32_t *const rows = RowControls();
    for (int i = 0; i < kRowCount; ++i)
        gui->EnableControl(kDialog, rows[i], true);
}
