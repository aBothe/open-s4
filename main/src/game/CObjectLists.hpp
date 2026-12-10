/* game/CObjectLists.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_COBJECTLISTS_HPP
#define S4R_COBJECTLISTS_HPP

#include "msvc6.h"

/* CObjectLists.cpp */

/* The per player lists of the game's objects by kind (the object at 0x6E4F80; the name is a guess: the
   class has no RTTI). Entries are object ids; the first one of a player and kind is at
   +0x1C + 4 * (kind + 83 * player). 0x4261D0 (original) counts them. */
namespace game::simulation {
struct CObjectLists {
    static CObjectLists &Instance() { return GAME_VAR(CObjectLists, 0x006E4F80); } /* the object at 0x6E4F80 */
    int FirstObject(int player, int kind); /* 0x426020 (ret 8) */
};
}
int CC_THISCALL S4R_CObjectLists_FirstObject(game::simulation::CObjectLists *self, int player, int kind);

#endif
