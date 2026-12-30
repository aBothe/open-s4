#ifndef S4R_GAME_STATES_STATEFACTORIES_HPP
#define S4R_GAME_STATES_STATEFACTORIES_HPP

/* The state factories of the rebuilt states (the values the state list stores, GameStateFactory). Each macro is the Create
 * member that the hook at the original address installs (the same symbol as its kHooks line in GameStart.cpp): the original
 * address is in the comment. A header of macros only: it includes the state headers, so a state header never includes it
 * (no cycle), and a .cpp includes it where a factory is used. */

#include "game/states/CStateGame.hpp"                              /* 0x4C4850 */
#include "game/states/CStateBriefing.hpp"                          /* 0x4C0EB0 */
#include "game/states/CStateCredits.hpp"                           /* 0x4C3270 */
#include "game/states/CStateEndStatistic.hpp"                      /* 0x4C3ED0 */
#include "game/states/CStateLocalType.hpp"                         /* 0x4D4560 */
#include "game/states/CStateMainMenu.hpp"                          /* 0x4D4A40 */
#include "game/states/CStateMessageBox.hpp"                        /* 0x4DC020 */
#include "game/states/CStateSlideshow.hpp"                         /* 0x4DC8E0 */
#include "game/states/CStateTutorial.hpp"                          /* 0x4DD060 */
#include "game/states/CStateVideo.hpp"                             /* 0x4DDE70 */
#include "game/states/campaigns/CStateAOCampaigns.hpp"             /* 0x4BF450 */
#include "game/states/campaigns/CStateCampaign3X3.hpp"             /* 0x4C2A10 */
#include "game/states/campaigns/CStateCampaignDark.hpp"            /* 0x4C2DF0 */
#include "game/states/campaigns/CStateMD2Campaigns.hpp"            /* 0x4D77F0 */
#include "game/states/campaigns/CStateMDCampaigns.hpp"             /* 0x4D9DB0 */
#include "game/states/campaigns/CStateXMD3Campaigns.hpp"           /* 0x4DF860 */
#include "game/states/lobby/CStateLobbyConnect.hpp"                /* 0x4CBEF0 */
#include "game/states/lobby/CStateLobbyGameSettings.hpp"           /* 0x4CD040 */
#include "game/states/lobby/CStateLobbyLoadMP.hpp"                 /* 0x4D1120 */
#include "game/states/lobby/CStateLobbyMapSettings.hpp"            /* 0x4D18F0 */
#include "game/states/lobby/CStateLobbyMultiplayerType.hpp"        /* 0x4D3A10 */
#include "game/savegame/CStateLoadGame.hpp"                        /* 0x4CAB50 */
#include "game/savegame/CStateLoadType.hpp"                        /* 0x4CB930 */

/* the main menu (CStateMainMenu) */
#define STATE_MAIN_MENU          (&::game::states::menus::CStateMainMenu::Create)
/* the slideshow at the start of the game (CStateSlideshow, parameter 0 is the startup) */
#define STATE_STARTUP            (&::game::states::menus::CStateSlideshow::Create)
/* the video (CStateVideo, parameter = video index) */
#define STATE_VIDEO              (&::game::states::menus::CStateVideo::Create)
/* the running game (CStateGame) */
#define STATE_GAME               (&::game::states::game::CStateGame::Create)
/* the message box (CStateMessageBox, parameter = text id) */
#define STATE_MESSAGE            (&::game::states::menus::CStateMessageBox::Create)
/* the multiplayer type menu (CStateLobbyMultiplayerType) */
#define STATE_MULTIPLAYER        (&::game::states::lobby::CStateLobbyMultiplayerType::Create)
/* the tutorial menu (CStateTutorial) */
#define STATE_TUTORIAL           (&::game::states::menus::CStateTutorial::Create)
/* the credits (CStateCredits) */
#define STATE_CREDITS            (&::game::states::menus::CStateCredits::Create)
/* the Mission CD campaigns menus (CStateMDCampaigns, CStateMD2Campaigns, CStateXMD3Campaigns) and the Add-On menu */
#define STATE_MENU_MISSIONCD     (&::game::states::addons::CStateMDCampaigns::Create)
#define STATE_MENU_ADDON         (&::game::states::addons::CStateAOCampaigns::Create)
#define STATE_MENU_MISSIONCD2    (&::game::states::addons::CStateMD2Campaigns::Create)
#define STATE_MENU_MISSIONCD3    (&::game::states::addons::CStateXMD3Campaigns::Create)
/* the network lobby with a loaded map (CStateLobbyLoadMP) */
#define STATE_NETGAME_LOBBY      (&::game::states::lobby::CStateLobbyLoadMP::Create)
/* the network game settings screen (CStateLobbyGameSettings) */
#define STATE_NETGAME            (&::game::states::lobby::CStateLobbyGameSettings::Create)
/* the lobby connect screen (CStateLobbyConnect, the state is made with one unused int) */
#define STATE_LOBBY_CONNECT      (&::game::states::lobby::CStateLobbyConnect::Create)
/* the Dark Tribe campaign menu (CStateCampaignDark) */
#define STATE_CAMPAIGN_DARK      (&CStateCampaignDark::Create)
/* the map settings of the lobby (CStateLobbyMapSettings, parameter = flag) */
#define STATE_LOBBY_MAP_SETTINGS (&::game::states::lobby::CStateLobbyMapSettings::Create)
/* the local type menu (CStateLocalType) */
#define STATE_LOCAL_TYPE         (&::game::states::campaigns::CStateLocalType::Create)
/* the campaign menu 3x3 (CStateCampaign3X3) */
#define STATE_CAMPAIGN_3X3       (&CStateCampaign3X3::Create)
/* the briefing (CStateBriefing, parameter = mission) */
#define STATE_BRIEFING           (&::game::states::campaigns::CStateBriefing::Create)
/* the end statistic of a game (CStateEndStatistic) */
#define STATE_END_STATISTIC      (&::game::states::menus::CStateEndStatistic::Create)
/* the load game type menu ("Load Game" in the main menu, CStateLoadType, parameter = kind of save) */
#define STATE_LOAD_TYPE          (&::game::states::menus::CStateLoadType::Create)
/* the list of saves (CStateLoadGame, parameter = kind of save) */
#define STATE_LOAD_GAME          (&::game::states::menus::CStateLoadGame::Create)

#endif
