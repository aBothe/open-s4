/* game/states/lobby/CStateLobbyGameSettings_OpenDialog.cpp - OpenDialog (0x4CF330) of the network game settings screen */
#include "msvc6.h"
#include "engine/IGuiEngine.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/LobbyGameSettingsDialogProc.hpp"
#include "game/GuiRefresh.hpp"
#include "engine/GuiDialog.hpp"

namespace {
constexpr engine::GuiDialog kDialogSkipApply = engine::GuiDialog::Dialog04;     /* the dialog when SkipApply (0x7B7673) is set */
constexpr engine::GuiDialog kDialogDefault = engine::GuiDialog::Dialog13;    /* the dialog otherwise */
}

namespace game::states::lobby {

/* 0x4cf330 (thiscall, no arguments; ret 0; the eax left by the GUI call is not read by the caller 0x4CD0A0):
 * the dialog id is 4 when SkipApply is set, else 0x13. It is stored at +0x8050 and in the page global 0x7B76BC, then the
 * GUI engine (0xA32A0C) opens it with the settings procedure 0x53A540 (S4R_LobbyGameSettingsDialogProc). The name is a guess from its job. */
void CStateLobbyGameSettings::OpenDialog()
{
    const engine::GuiDialog dialog = SkipApply() ? kDialogSkipApply : kDialogDefault;
    m_dialog = dialog;
    ::GuiRefresh::SettingsPageDialog() = dialog;
    engine::IGuiEngine::Current()->OpenDialog(dialog, S4R_LobbyGameSettingsDialogProc);
}

}

/* hook entry point for 0x4CF330: thiscall, no arguments, no result */
void CC_THISCALL S4R_CStateLobbyGameSettings_OpenDialog(::game::states::lobby::CStateLobbyGameSettings *self)
{
    self->OpenDialog();
    S4R_NO_TAIL_JUMP();
}
