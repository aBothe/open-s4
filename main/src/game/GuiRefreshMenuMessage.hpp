/* game/GuiRefreshMenuMessage.hpp - the hook of CGuiEventHandler::HandleMenuMessage (0x562110): the menu selection and wait messages.
   The method is declared in CGuiEventHandler.hpp. */
#pragma once

#include "msvc6.h"
#include "CGuiEventHandler.hpp"

/* 0x562110 (thiscall, one stack argument: the message; ret 4; returns bool in al): the hook thunk for HandleMenuMessage */
uint8_t CC_THISCALL S4R_CGuiEventHandler_HandleMenuMessage(CGuiEventHandler *self, const engine::CEvn_Event *message);
