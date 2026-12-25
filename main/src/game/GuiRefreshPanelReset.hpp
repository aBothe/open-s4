/* game/GuiRefreshPanelReset.hpp - the hook of CGuiEventHandler::ResetPanelDialogs (0x560960): the messages sent before a panel is opened,
   and the closing of the panel dialogs. The method is declared in CGuiEventHandler.hpp. */
#ifndef S4R_GUIREFRESHPANELRESET_HPP
#define S4R_GUIREFRESHPANELRESET_HPP

#include "msvc6.h"
#include "CGuiEventHandler.hpp"

/* 0x560960 (thiscall, no arguments; ret 0): the hook thunk; calls CGuiEventHandler::ResetPanelDialogs on self */
void CC_THISCALL S4R_CGuiEventHandler_ResetPanelDialogs(CGuiEventHandler *self);

#endif
