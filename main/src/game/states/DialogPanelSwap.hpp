/* game/states/DialogPanelSwap.hpp - the panel swap that the in-game dialogs 4, 5 and 6 make on a control: the panel dialog (+0x1C of
 * the CGuiEventHandler at 0xA32A30) is closed when it is set (not -1) and set to -1, then the new dialog is opened with its
 * procedure and becomes the panel dialog. Nothing happens without the handler. An inline function in game::states::dialogproc. */
#ifndef S4R_GAME_STATES_DIALOGPANELSWAP_HPP
#define S4R_GAME_STATES_DIALOGPANELSWAP_HPP

#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "engine/IGuiEngine.hpp"

namespace game {
namespace states {
namespace dialogproc {

/* the swap to the dialog (its number and procedure); the handler is read first, as the original does */
inline void SwapPanelDialog(int dialog, GuiDialogProc proc)
{
    if (CGuiEventHandler::Current() == nullptr)
        return;
    const int32_t panel = CGuiEventHandler::Current()->panelDialog;
    if (panel != -1) {
        ::engine::IGuiEngine::Current()->CloseDialog(panel);
        CGuiEventHandler::Current()->panelDialog = -1;
    }
    ::engine::IGuiEngine::Current()->OpenDialog(dialog, proc);
    CGuiEventHandler::Current()->panelDialog = dialog;
}

} // namespace dialogproc
} // namespace states
} // namespace game

#endif
