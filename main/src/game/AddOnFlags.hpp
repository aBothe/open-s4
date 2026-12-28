/* game/AddOnFlags.hpp - the add-on flags byte of S4_Main.exe, see s4.h */
#ifndef S4R_GAME_ADDONFLAGS_HPP
#define S4R_GAME_ADDONFLAGS_HPP

#include "msvc6.h"

namespace AddOnFlags {

/* 0x00A15880: bit 0 is the add-on content available flag (set by the main menu, the random map parameters and the map settings) */
inline uint8_t &Bits() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x00A15880)); }

} /* namespace AddOnFlags */

#endif
