/* game/states/lobby/SLobbyPlayerSlot.hpp - SLobbyPlayerSlot */
#ifndef S4R_SLOBBYPLAYERSLOT_HPP
#define S4R_SLOBBYPLAYERSLOT_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_string.h"

namespace game::states::lobby {

/* One element of the eight-element array at CStateLobbyGameSettings +0x004 (stride 0x838; element constructor 0x4D0550,
 * destructor 0x4CD650), as slot 3 (0x4CDB60) writes it from the CGameSettings arrays. The array is still declared with the
 * type Record in the class (the layout of the static summary record at 0x7B7618); this is its view in slot 3. */
struct SLobbyPlayerSlot {
    uint8_t            closed;       /* +0x000: CGameSettings m_1a0 */
    uint8_t            pad001[3];
    int32_t            team;         /* +0x004: m_team */
    msvc6::MsvcWString name;         /* +0x008 */
    int32_t            startSlot;    /* +0x018: m_slot */
    int32_t            race;         /* +0x01C: m_race, only when some player's m_1ac is not 6 */
    int32_t            logo;         /* +0x020: m_158; a change sets the dirty flag of the player */
    int32_t            displayedNumber; /* +0x024: m_1d0; shown as a number in row 6 ("-" when 0) */
    int32_t            state28;      /* +0x028: 0, 1 or 2: m_258 of a human against two thresholds */
    int32_t            choiceValue;  /* +0x02C: m_1ac; selects the row 8 image, and 6 (kNoValue) sets ApplyOnDtor for the own player */
    int32_t            playerType;   /* +0x030: m_playerType */
    uint8_t            isLocal;      /* +0x034 */
    uint8_t            pad035[0x835 - 0x35];
    uint8_t            isFreeSlot;   /* +0x835 */
    uint8_t            pad836[2];

    /* 0x4D0550 (thiscall, no arguments; plain ret; returns this): the element constructor. Sets closed = 1, team = 0, the name to
     * the empty wide text, and the fields from startSlot to isLocal to 0. */
    SLobbyPlayerSlot *Construct();
};
static_assert(sizeof(SLobbyPlayerSlot) == 0x838, "a slot is 0x838 bytes");
static_assert(offsetof(SLobbyPlayerSlot, name) == 0x008, "SLobbyPlayerSlot::name");
static_assert(offsetof(SLobbyPlayerSlot, team) == 0x004, "SLobbyPlayerSlot::team");
static_assert(offsetof(SLobbyPlayerSlot, logo) == 0x020, "SLobbyPlayerSlot::logo");
static_assert(offsetof(SLobbyPlayerSlot, isLocal) == 0x034, "SLobbyPlayerSlot::isLocal");
static_assert(offsetof(SLobbyPlayerSlot, isFreeSlot) == 0x835, "SLobbyPlayerSlot::isFreeSlot");

} /* namespace game::states::lobby */

/* 0x4D0550 (thiscall, no arguments; plain ret; returns this): the thunk of SLobbyPlayerSlot::Construct */
void *CC_THISCALL S4R_SLobbyPlayerSlot_Construct(game::states::lobby::SLobbyPlayerSlot *self);

#endif
