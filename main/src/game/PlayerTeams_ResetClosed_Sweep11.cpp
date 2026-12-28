/* game/PlayerTeams_ResetClosed_Sweep11.cpp - PlayerTeams::ResetClosed (0x5183C0), the variant of Reset (0x5183A0) that leaves both
   flags at 0: the table is cleared (0xC2 dwords from 0x8076C8), the enable flag 0x8079D0 and the lock flag 0x8079D4 are 0. */
#include "msvc6.h"
#include "game/PlayerTeams.hpp"

namespace game {

/* 0x5183C0 (cdecl, no arguments; plain ret; eax = 0 at the ret) */
void PlayerTeams::ResetClosed()
{
    for (uint32_t index = 0; index < 0xC2u; ++index) {
        Word(index) = 0;
    }
    TeamsOpen() = 0;
    TeamsLocked() = 0;
}

}

/* 0x5183C0 (cdecl, no arguments; plain ret; the result is eax = 0, which the original leaves there) */
uint32_t CC_CDECL S4R_PlayerTeams_ResetClosed(void)
{
    game::PlayerTeams::ResetClosed();
    S4R_NO_TAIL_JUMP();
    return 0;
}
