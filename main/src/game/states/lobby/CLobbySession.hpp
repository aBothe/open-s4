/* game/states/lobby/CLobbySession.hpp - CLobbySession */
#ifndef S4R_GAME_STATES_LOBBY_CLOBBYSESSION_HPP
#define S4R_GAME_STATES_LOBBY_CLOBBYSESSION_HPP

#include <stddef.h>
#include "msvc6.h"

namespace game::states::lobby {

/* one session of the list (0x48 bytes, at this + 4 + 0x48 * index): the name (wide, +0x00), the name's file
 * (+0x10), the map file (+0x20), and the words the game settings take (+0x34, +0x40 and the flag +0x44). The element
 * ctor and dtor only handle the three strings; the other fields are written by the (original) HandleEvent. */
struct CLobbySession {
    msvc6::MsvcWString name;    /* +0x00 (wide) */
    msvc6::MsvcString  file;    /* +0x10 */
    msvc6::MsvcString  mapFile; /* +0x20 */
    uint8_t            pad30[4];
    uint32_t           word34;  /* +0x34 */
    uint8_t            pad38[8];
    uint32_t           word40;  /* +0x40 */
    uint8_t            flag44;  /* +0x44 */
    uint8_t            pad45[3];
};
static_assert(sizeof(CLobbySession) == 0x48, "CLobbySession is 0x48 bytes");
static_assert(offsetof(CLobbySession, file) == 0x10, "CLobbySession::file");
static_assert(offsetof(CLobbySession, mapFile) == 0x20, "CLobbySession::mapFile");
static_assert(offsetof(CLobbySession, word34) == 0x34, "CLobbySession::word34");
static_assert(offsetof(CLobbySession, word40) == 0x40, "CLobbySession::word40");
static_assert(offsetof(CLobbySession, flag44) == 0x44, "CLobbySession::flag44");

} /* namespace game::states::lobby */

#endif
