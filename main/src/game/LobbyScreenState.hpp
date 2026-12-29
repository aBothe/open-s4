/* game/LobbyScreenState.hpp - LobbyScreenState (name is a guess): the variables of the lobby and map screens, 0x7B75C0 to
   0x7B872C in the exe, all zero at the start. The layout is the exe's, as the static object at 0x7B76E8 spans several of them
   (StaticStringsAt7B76E8, the summary record). The accessors that use them name each one. A variable of the rebuild now (engine/MovedGlobals.cpp). */
#ifndef S4R_GAME_LOBBYSCREENSTATE_HPP
#define S4R_GAME_LOBBYSCREENSTATE_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/StartResourceLevel.hpp"

namespace game {

struct LobbyScreenState {
    static LobbyScreenState &Instance() { return s_instance; }

    uint8_t  staticObjectBytes3[4];  /* guard bytes; not used */
    uint32_t loadTypeLastRender;     /* game::savegame::LoadMenuGlobals */
    uint8_t  loadTypeRenderInit;
    uint8_t  unused75C9[7];
    uint8_t  connectErrorShown;      /* CStateLobbyConnect from here to connectErrorCode */
    uint8_t  staticObjectBytes4[2];
    uint8_t  connectFlags;
    uint8_t  unused75D4[4];
    int32_t  connectNameLimit;       /* the static object at 0x7B75D8 (StaticStringsAt7B75D8) starts here */
    int32_t  connectSessionCount;
    int32_t  connectScrollTarget;
    char   **connectSessions;
    msvc6::MsvcWString connectWideName;
    msvc6::MsvcString  connectName;
    uint32_t connectRenderTime;
    uint32_t connectNetTime;
    uint32_t connectErrorCode;
    uint8_t  unused7614[4];
    uint8_t  summaryRecord[0x44];    /* the record of the summary panel (CStateLobbyGameSettings::Record) starts here; its
                                        fields overlap the variables up to stateCodeFlag */
    void     *playerRecords;        /* CStateLobbyGameSettings::Records */
    uint8_t  unused7660[0x12];
    uint8_t  skipFlag7672;
    uint8_t  skipApply;
    uint8_t  cursorFlag7674;
    uint8_t  unused7675[0x23];
    int32_t  userLogoImage;
    uint8_t  unused769C[0x10];
    uint8_t  lobbyReadyFlag;
    uint8_t  unused76AD[0xF];
    int32_t  settingsPageDialog;
    uint8_t  applyOnDestruction;
    uint8_t  lastCode;
    uint8_t  selectFlag76C2;
    uint8_t  stateCodeFlag;         /* CGameSettings::StateCodeFlag */
    uint8_t  codeFlag;
    uint8_t  unused76C5[0x3];
    uint32_t settingsLastRender;
    uint8_t  staticObjectBytes[2];  /* guard bytes of the C++ library's static objects; not used */
    uint8_t  settingsFrameInit;
    uint8_t  unused76CF[0x1];
    wchar_t  emptyName[2];          /* CGameSettings::EmptyName */
    uint8_t  loadFrameInit;
    uint8_t  unused76D5[0x3];
    uint32_t loadLastRender;
    uint8_t  staticObjectBytes2[2];
    uint8_t  unused76DE[0x2];
    uint8_t  stringsDestroyed;      /* the once flag of the destructor of multiplayer texts */
    uint8_t  unused76E1[0x7];
    uint32_t mapScreenObject;       /* the static object at 0x7B76E8 (StaticStringsAt7B76E8) starts here */
    uint8_t  byte76EC;
    uint8_t  unused76ED[0x3];
    int32_t  mapCount;
    int32_t  mapListMode;
    void     **mapCursor;
    int32_t  players;
    int32_t  teams;
    int32_t  selectedMapIndex;
    ::game::StartResourceLevel  startResourceLevel;
    int32_t  cycle;
    int32_t  unnamed7710;
    msvc6::MsvcString  selectedText;
    uint8_t  flag24;
    uint8_t  flag25;
    uint8_t  cycleA;
    uint8_t  cycleB;
    uint8_t  flag28;
    uint8_t  unused7729[0x3];
    msvc6::MsvcWString gameName;
    msvc6::MsvcString  editText;
    int32_t  mainMenuDialog;
    uint8_t  buttonFlags;
    uint8_t  buttonFlagB;
    uint8_t  unused7752[0x6];
    msvc6::MsvcString  singleText;
    msvc6::MsvcString  multiText;
    msvc6::MsvcString  userText;
    uint8_t  netError;
    uint8_t  unused7789[0x3];
    void     *mapEntries[1000];     /* the list of the maps found (CStateLobbyMapSettings) */

private:
    static LobbyScreenState s_instance;
};

inline LobbyScreenState LobbyScreenState::s_instance{};

static_assert(offsetof(LobbyScreenState, skipFlag7672) == 0xB2, "LobbyScreenState::skipFlag7672");
static_assert(offsetof(LobbyScreenState, skipApply) == 0xB3, "LobbyScreenState::skipApply");
static_assert(offsetof(LobbyScreenState, cursorFlag7674) == 0xB4, "LobbyScreenState::cursorFlag7674");
static_assert(offsetof(LobbyScreenState, userLogoImage) == 0xD8, "LobbyScreenState::userLogoImage");
static_assert(offsetof(LobbyScreenState, lobbyReadyFlag) == 0xEC, "LobbyScreenState::lobbyReadyFlag");
static_assert(offsetof(LobbyScreenState, settingsPageDialog) == 0xFC, "LobbyScreenState::settingsPageDialog");
static_assert(offsetof(LobbyScreenState, applyOnDestruction) == 0x100, "LobbyScreenState::applyOnDestruction");
static_assert(offsetof(LobbyScreenState, lastCode) == 0x101, "LobbyScreenState::lastCode");
static_assert(offsetof(LobbyScreenState, selectFlag76C2) == 0x102, "LobbyScreenState::selectFlag76C2");
static_assert(offsetof(LobbyScreenState, stateCodeFlag) == 0x103, "LobbyScreenState::stateCodeFlag");
static_assert(offsetof(LobbyScreenState, codeFlag) == 0x104, "LobbyScreenState::codeFlag");
static_assert(offsetof(LobbyScreenState, settingsLastRender) == 0x108, "LobbyScreenState::settingsLastRender");
static_assert(offsetof(LobbyScreenState, settingsFrameInit) == 0x10E, "LobbyScreenState::settingsFrameInit");
static_assert(offsetof(LobbyScreenState, emptyName) == 0x110, "LobbyScreenState::emptyName");
static_assert(offsetof(LobbyScreenState, loadFrameInit) == 0x114, "LobbyScreenState::loadFrameInit");
static_assert(offsetof(LobbyScreenState, loadLastRender) == 0x118, "LobbyScreenState::loadLastRender");
static_assert(offsetof(LobbyScreenState, stringsDestroyed) == 0x120, "LobbyScreenState::stringsDestroyed");
static_assert(offsetof(LobbyScreenState, mapScreenObject) == 0x128, "LobbyScreenState::mapScreenObject");
static_assert(offsetof(LobbyScreenState, byte76EC) == 0x12C, "LobbyScreenState::byte76EC");
static_assert(offsetof(LobbyScreenState, mapCount) == 0x130, "LobbyScreenState::mapCount");
static_assert(offsetof(LobbyScreenState, mapListMode) == 0x134, "LobbyScreenState::mapListMode");
static_assert(offsetof(LobbyScreenState, mapCursor) == 0x138, "LobbyScreenState::mapCursor");
static_assert(offsetof(LobbyScreenState, players) == 0x13C, "LobbyScreenState::players");
static_assert(offsetof(LobbyScreenState, teams) == 0x140, "LobbyScreenState::teams");
static_assert(offsetof(LobbyScreenState, selectedMapIndex) == 0x144, "LobbyScreenState::selectedMapIndex");
static_assert(offsetof(LobbyScreenState, startResourceLevel) == 0x148, "LobbyScreenState::startResourceLevel");
static_assert(offsetof(LobbyScreenState, cycle) == 0x14C, "LobbyScreenState::cycle");
static_assert(offsetof(LobbyScreenState, unnamed7710) == 0x150, "LobbyScreenState::unnamed7710");
static_assert(offsetof(LobbyScreenState, selectedText) == 0x154, "LobbyScreenState::selectedText");
static_assert(offsetof(LobbyScreenState, flag24) == 0x164, "LobbyScreenState::flag24");
static_assert(offsetof(LobbyScreenState, flag25) == 0x165, "LobbyScreenState::flag25");
static_assert(offsetof(LobbyScreenState, cycleA) == 0x166, "LobbyScreenState::cycleA");
static_assert(offsetof(LobbyScreenState, cycleB) == 0x167, "LobbyScreenState::cycleB");
static_assert(offsetof(LobbyScreenState, flag28) == 0x168, "LobbyScreenState::flag28");
static_assert(offsetof(LobbyScreenState, gameName) == 0x16C, "LobbyScreenState::gameName");
static_assert(offsetof(LobbyScreenState, editText) == 0x17C, "LobbyScreenState::editText");
static_assert(offsetof(LobbyScreenState, mainMenuDialog) == 0x18C, "LobbyScreenState::mainMenuDialog");
static_assert(offsetof(LobbyScreenState, buttonFlags) == 0x190, "LobbyScreenState::buttonFlags");
static_assert(offsetof(LobbyScreenState, buttonFlagB) == 0x191, "LobbyScreenState::buttonFlagB");
static_assert(offsetof(LobbyScreenState, singleText) == 0x198, "LobbyScreenState::singleText");
static_assert(offsetof(LobbyScreenState, multiText) == 0x1A8, "LobbyScreenState::multiText");
static_assert(offsetof(LobbyScreenState, userText) == 0x1B8, "LobbyScreenState::userText");
static_assert(offsetof(LobbyScreenState, netError) == 0x1C8, "LobbyScreenState::netError");
static_assert(offsetof(LobbyScreenState, mapEntries) == 0x1CC, "LobbyScreenState::mapEntries");
static_assert(offsetof(LobbyScreenState, loadTypeLastRender) == 0x4, "LobbyScreenState::loadTypeLastRender");
static_assert(offsetof(LobbyScreenState, connectErrorShown) == 0x10, "LobbyScreenState::connectErrorShown");
static_assert(offsetof(LobbyScreenState, connectNameLimit) == 0x18, "LobbyScreenState::connectNameLimit");
static_assert(offsetof(LobbyScreenState, connectWideName) == 0x28, "LobbyScreenState::connectWideName");
static_assert(offsetof(LobbyScreenState, connectRenderTime) == 0x48, "LobbyScreenState::connectRenderTime");
static_assert(offsetof(LobbyScreenState, summaryRecord) == 0x58, "LobbyScreenState::summaryRecord");
static_assert(offsetof(LobbyScreenState, playerRecords) == 0x9C, "LobbyScreenState::playerRecords");
static_assert(sizeof(LobbyScreenState) == 0x116C, "LobbyScreenState");

} // namespace game

#endif
