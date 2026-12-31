/* game/AddOnFlags.hpp - the add-on flags byte of S4_Main.exe, see s4.h */
#pragma once

#include <stdint.h>

namespace AddOnFlags {

/* 0x00A15880: bit 0 is the add-on content available flag (set by the main menu, the random map parameters and the map settings) */
inline uint8_t &Bits() { static uint8_t value; return value; }

} /* namespace AddOnFlags */
