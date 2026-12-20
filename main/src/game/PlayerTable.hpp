/* game/PlayerTable.hpp - the per-player records of the game: the local player's index and the fields of each player's record.
   One record per player, 0x30 bytes each, from the table at 0x7D19B4. The index of a player is its slot (0 to 11). Read through
   the accessor each time, so no file repeats the addresses. */
#ifndef S4R_GAME_PLAYERTABLE_HPP
#define S4R_GAME_PLAYERTABLE_HPP

#include "msvc6.h"

namespace game {

class PlayerTable {
public:
    /* one static view, with no data members: the globals are read on each call */
    static PlayerTable Get()
    {
        return PlayerTable();
    }

    /* the index of the local player (the player at the screen), the global at 0x7D2080 */
    int LocalPlayer() const
    {
        return *reinterpret_cast<const int *>(0x007D2080);
    }

    /* an int field of a player's record: the record starts at 0x7D19B4 + player * 0x30 */
    int &Field(unsigned player, unsigned offset) const
    {
        return *reinterpret_cast<int *>(static_cast<uintptr_t>(0x007D19B4u + player * 0x30u + offset));
    }

    /* 0x508F80 (cdecl, one argument, ret 0): the first dword of the player's record (the race or kind; the name is a guess) */
    int Race(unsigned player) const
    {
        return Field(player, 0);
    }
};

} /* namespace game */

/* 0x508F80 */
inline int32_t CC_CDECL S4R_PlayerTable_Race(uint32_t player)
{
    return game::PlayerTable::Get().Race(player);
}

#endif
