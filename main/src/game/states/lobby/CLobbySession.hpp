/* game/states/lobby/CLobbySession.hpp - CLobbySession */
#ifndef S4R_GAME_STATES_LOBBY_CLOBBYSESSION_HPP
#define S4R_GAME_STATES_LOBBY_CLOBBYSESSION_HPP

#include <stddef.h>
#include "msvc6.h"

namespace game::states::lobby {

/* one session of the list (0x48 bytes, at this + 4 + 0x48 * index): the name (wide, +0x00), the name's file
 * (+0x10), the map file (+0x20), and the words the game settings take (+0x30, +0x34, +0x38, +0x40 and the flags +0x3C,
 * +0x44, +0x45). The element ctor and dtor only handle the three strings; CStateLobbyConnect::RebuildSessionList
 * (0x57D0E0) fills the rest from a record of the game host's second list (SListBRecord). */
struct CLobbySession {
    msvc6::MsvcWString name;    /* +0x00 (wide) */
    msvc6::MsvcString  file;    /* +0x10 */
    msvc6::MsvcString  mapFile; /* +0x20 */
    uint32_t           sessionPlayerCountCopy;  /* +0x30: the record's word +0x156; the host writes m_sessionPlayerCount to both +0x152 and +0x156 (CGameHost_LoadIni) */
    uint32_t           sessionPlayerCount; /* +0x34: the record's word +0x152; the settings' m_sessionPlayerCount */
    uint32_t           word38;  /* +0x38: set to 0 */
    uint8_t            flag3C;  /* +0x3C: the record's byte +0x15A */
    uint8_t            pad3D[3];
    uint32_t           hostAddress; /* +0x40: the record's key; passed as the host address to LoadMap (a guess from that call) */
    uint8_t            isSavegame;  /* +0x44: the record's byte +0x163; the settings' m_isSavegame */
    uint8_t            flag45;  /* +0x45: the record's byte +0x168 */
    uint8_t            pad46[2];
};
static_assert(sizeof(CLobbySession) == 0x48, "CLobbySession is 0x48 bytes");
static_assert(offsetof(CLobbySession, file) == 0x10, "CLobbySession::file");
static_assert(offsetof(CLobbySession, mapFile) == 0x20, "CLobbySession::mapFile");
static_assert(offsetof(CLobbySession, sessionPlayerCountCopy) == 0x30, "CLobbySession::sessionPlayerCountCopy");
static_assert(offsetof(CLobbySession, sessionPlayerCount) == 0x34, "CLobbySession::sessionPlayerCount");
static_assert(offsetof(CLobbySession, word38) == 0x38, "CLobbySession::word38");
static_assert(offsetof(CLobbySession, flag3C) == 0x3C, "CLobbySession::flag3C");
static_assert(offsetof(CLobbySession, hostAddress) == 0x40, "CLobbySession::hostAddress");
static_assert(offsetof(CLobbySession, isSavegame) == 0x44, "CLobbySession::isSavegame");
static_assert(offsetof(CLobbySession, flag45) == 0x45, "CLobbySession::flag45");

} /* namespace game::states::lobby */

#endif
