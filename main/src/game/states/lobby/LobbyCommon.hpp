/* game/states/lobby/LobbyCommon.hpp - part of the address map of S4_Main.exe, see s4.h
 * What the five multiplayer lobby screens share (a helper, not a state): the 30 ms frame of the Run functions and the
 * constants of the lobby's events. The states' own code is in their CStateLobby*.cpp files. */
#ifndef S4R_LOBBYCOMMON_HPP
#define S4R_LOBBYCOMMON_HPP

#include "msvc6.h"

#define LOBBY_FRAME_MS      30   /* the screen is drawn at most every 30 ms (the Run functions of the lobby states) */
#define LOBBY_EV_KEY        0x0B /* keyboard events: wParam = virtual key (the lobby states' HandleEvent) */
#define LOBBY_VK_ESC        0x1B

namespace game::states::lobby {

/* a frame at most every 30 ms: the first call starts the clock (the flag and the time are the state's own globals);
 * RenderGui, then RenderFrame(false, false) and ShowFrame on the GFX engine. Always returns true. */
bool RunFrame(uint8_t &initFlag, DWORD &lastRender);

}

#endif
