/* game/SJoiningPlayer.hpp - SJoiningPlayer */
#ifndef S4R_GAME_SJOININGPLAYER_HPP
#define S4R_GAME_SJOININGPLAYER_HPP

#include <stddef.h>
#include <stdint.h>

namespace game {

/* the record of a player who is to get a slot of the settings (CGameSettings::SeatJoiningPlayer, 0x57CD20). Only the fields that
 * function reads are named; the sizes of the gaps and the full size of the record are not known. */
struct __attribute__((packed)) SJoiningPlayer {
    wchar_t name[32];        /* +0x00: zero terminated (read with wcslen; the length of the buffer is a guess) */
    uint8_t unknown40;       /* +0x40 */
    int32_t address;         /* +0x41 (unaligned): the network address, 0 for none */
    uint8_t unknown45[0x19]; /* +0x45 */
    uint8_t becomeHuman;     /* +0x5E: when set, a player with an address also makes the slot a human one (type 1) */
};
static_assert(offsetof(SJoiningPlayer, address) == 0x41, "SJoiningPlayer::address");
static_assert(offsetof(SJoiningPlayer, becomeHuman) == 0x5E, "SJoiningPlayer::becomeHuman");

} /* namespace game */

#endif
