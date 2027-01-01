/* SendCommand.hpp - menu commands to the current state */
#pragma once

/* CGameStateHandler.cpp: send a menu command to the current state (CEvn_Event built like the game's inline code) */
void S4R_SendCommand(unsigned type, unsigned wParam = 0, unsigned lParam = 0);
