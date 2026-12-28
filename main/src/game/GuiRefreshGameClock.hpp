/* game/GuiRefreshGameClock.hpp - the game clock text: the clear of the flag 0xA161B4 and the call of the clock refresh 0x5420B0. A free function. */
#ifndef S4R_GUIREFRESHGAMECLOCK_HPP
#define S4R_GUIREFRESHGAMECLOCK_HPP

#include "msvc6.h"

/* 0x542C40 (cdecl, no arguments; ret 0): the byte 0xA161B4 (flag, not named) is set to 0. Then, when the text manager exists (0xA32A3C),
   the clock refresh 0x5420B0 runs (a tail jump in the original; here a call that returns to the same caller, which reads no eax). */
void CC_CDECL S4R_RefreshGameClock(void);

/* 0x5420B0 (cdecl, no arguments; ret 0): the clock, the map name, the icons and the team or player table (GuiRefreshGameClockPanel.cpp) */
void CC_CDECL S4R_RefreshGameClockPanel(void);

namespace GuiRefreshGameClock {

/* 0x00A161B4 */
inline uint8_t &ClockFlag() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A161B4)); }

} /* namespace GuiRefreshGameClock */

#endif
