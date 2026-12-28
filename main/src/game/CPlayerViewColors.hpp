/* game/CPlayerViewColors.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CPLAYERVIEWCOLORS_HPP
#define S4R_CPLAYERVIEWCOLORS_HPP

#include "msvc6.h"

/* CGameRun.cpp (S4R_UpdatePlayerColors): the player colours as seen by the local player. Three dwords per player from
   0x7D1410 (player 1): own (0x7D1470), allied (0x7D147C) or enemy (0x7D1488) colours. */
namespace game {
struct CPlayerViewColors {
    /* the colour of player p (1..8): 0xC bytes per player from 0x7D1410 */
    static int *Of(int p) { return reinterpret_cast<int *>(0x007D1410u + 0xC * (p - 1)); }
    static int *Own() { return reinterpret_cast<int *>(0x007D1470u); }
    static int *Ally() { return reinterpret_cast<int *>(0x007D147Cu); }
    static int *Enemy() { return reinterpret_cast<int *>(0x007D1488u); }
};
}

#endif
