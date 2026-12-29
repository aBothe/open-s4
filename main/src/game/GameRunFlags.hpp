/* game/GameRunFlags.hpp - the flag byte of the game run at 0x7B8B64, see s4.h */
#ifndef S4R_GAME_GAMERUNFLAGS_HPP
#define S4R_GAME_GAMERUNFLAGS_HPP

#include <stdint.h>

namespace GameRunFlags {

/* 0x007B8B64: set to 1 when the game state starts the run (CStateGame_InitGameRun) and cleared by the game run (CGameRun.cpp) */
inline uint8_t &Byte7B8B64() { static uint8_t value{}; return value; } /* 0x7B8B64 */

} /* namespace GameRunFlags */

#endif
