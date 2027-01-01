/*
 * game/states/dialogproc/SpecialistControls.cpp - 0x567CC0 (cdecl, no arguments; ret 0; ported from the listing): the visibility of the
 * controls of dialog 0x1E, called by the texts message of the dialog (SpecialistMessageProc.cpp).
 *   The selection (0xA30CB8) is cleared first. Nothing else happens when the text manager (0xA32A3C) does not exist.
 *   When the game type is type 3 (CGameType::IsType3, the economy game), the controls 0x4E5, 0x4F2, 0x4EC, 0x4FD and 0x502
 *   are hidden. The controls 0x4F3 and 0x501 are always hidden, the radio control 0x4E3 is selected, and the rows are
 *   refreshed by S4R_RefreshDialog1ERows (0x567A40).
 */
#include "msvc6.h"
#include "engine/IGuiEngine.hpp"
#include "game/CGameType.hpp"
#include "game/GuiRefresh.hpp"
#include "game/states/dialogproc/SpecialistControls.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

constexpr engine::GuiDialog DIALOG_1E = engine::GuiDialog::Dialog1E;

/* the selection of the radio controls (0xA30CB8), shared with SpecialistMessageProc.cpp */

/* the GUI engine (0xA32A0C) */
engine::IGuiEngine *Gui() { return engine::IGuiEngine::Current(); }

} // namespace

/* 0x567CC0 (cdecl, no arguments; ret 0; see the header comment above). */
void CC_CDECL S4R_SpecialistControls(void)
{
    ::SpecialistControls::Selection() = 0;
    if (resources::CTextManager::Current() == nullptr)
        return;
    if (game::CGameType::Current()->IsType3()) {
        Gui()->SetControlVisibility(DIALOG_1E, ControlWord(GuiButton::SpecialistSaboteur), false);
        Gui()->SetControlVisibility(DIALOG_1E, 0x4F2, false);
        Gui()->SetControlVisibility(DIALOG_1E, 0x4EC, false);
        Gui()->SetControlVisibility(DIALOG_1E, 0x4FD, false);
        Gui()->SetControlVisibility(DIALOG_1E, 0x502, false);
    }
    Gui()->SetControlVisibility(DIALOG_1E, 0x4F3, false);
    Gui()->SetControlVisibility(DIALOG_1E, 0x501, false);
    Gui()->SelectControl(DIALOG_1E, ControlWord(GuiButton::SpecialistGardener), true);
    S4R_RefreshDialog1ERows();
}
