/* game/states/dialogproc/DialogPanelSwap.hpp - the panel swap that the in-game dialogs 4, 5 and 6 make on a control: the panel dialog (+0x1C of
 * the CGuiEventHandler at 0xA32A30) is closed when it is set (not -1) and set to -1, then the new dialog is opened with its
 * procedure and becomes the panel dialog. Nothing happens without the handler. An inline function in game::states::dialogproc. */
#pragma once

#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/GuiDialog.hpp"

namespace game {
namespace states {
namespace dialogproc {

/* the swap to the dialog (its number and procedure); the handler is read first, as the original does */
inline void SwapPanelDialog(engine::GuiDialog dialog, GuiDialogProc proc)
{
    if (CGuiEventHandler::Current() == nullptr)
        return;
    const engine::GuiDialog panel = CGuiEventHandler::Current()->panelDialog;
    if (panel != engine::GuiDialog::None) {
        ::engine::IGuiEngine::Current()->CloseDialog(panel);
        CGuiEventHandler::Current()->panelDialog = engine::GuiDialog::None;
    }
    ::engine::IGuiEngine::Current()->OpenDialog(dialog, proc);
    CGuiEventHandler::Current()->panelDialog = dialog;
}

} // namespace dialogproc
} // namespace states
} // namespace game
