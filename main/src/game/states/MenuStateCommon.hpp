/* game/states/MenuStateCommon.hpp - what the single player menu states share: dialog and command ids, the globals
 * of their dialogs and small helpers (private to the CState* files of the single player menus) */
#ifndef S4R_MENUSTATECOMMON_HPP
#define S4R_MENUSTATECOMMON_HPP

#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "game/net/CGameHost.hpp"
#include "config/CConfigManager.hpp"
#include "game/SErrorDialogText.hpp"
#include "game/states/campaigns/SCampaignMenuState.hpp"

#define DLG_LOCAL_TYPE    7
#define DLG_CAMPAIGN_3X3  8
#define DLG_BRIEFING      0x0A
#define DLG_END_STATISTIC 0x0D
#define DLG_ERROR         0x14
#define DLG_STAT_DETAILS  0x15

/* commands (engine::CEvn_Event::type) */
#define EV_KEY_B                 0x0B /* keyboard events: wParam = virtual key */
#define EV_KEY_D                 0x0D
#define VK_ESC                   0x1B
#define CMD_LT_CAMPAIGN_DARK     0x60
#define CMD_LT_CAMPAIGN_3X3      0x61
#define CMD_LT_FREE_GAME         0x62
#define CMD_LT_BACK              0x63
#define CMD_3X3_MISSION          0x66 /* wParam = mission 0..2, lParam = row 0 Romans, 1 Vikings, 2 Mayas */
#define CMD_3X3_BACK             0x67
#define CMD_BRIEFING_BACK        0x70
#define CMD_BRIEFING_OK          0x71
#define CMD_CLOSE_ERROR          0x72
#define CMD_BRIEFING_GUI_CLOSED  0x78
#define CMD_STAT_DETAILS         0x73 /* wParam = page 1..8 */
#define CMD_STAT_CLOSE           0x74
#define CMD_STAT_DETAILS_CLOSE   0x75
#define CMD_STAT_ESC             0x5D

/* ------------------------------------------------------------------------ */
/* game data used here                                                       */
/* ------------------------------------------------------------------------ */

/* the campaign menu id and the progress: game::states::campaigns::SCampaignMenuState (SCampaignMenuState.hpp);
   the format strings and briefing images: CStateBriefing (CStateBriefing.hpp) */
/* text ids per campaign (1..4), [mission]: subtitle, text, picture text, title */

/* the scrolling text box of the briefing (object at 0xA0A548) */

#define FUN_00535c60_InitStatDetails   ((void (CC_CDECL *)(int))0x00535C60)
#define StatDetailsDialogProc          ((GuiDialogProc)0x00538AF0) /* dialog 0x15 */

/* delete g_gameSettings (inlined: ~CGameSettings + operator delete) */
static inline void DeleteGameSettings()
{
    char *gs = reinterpret_cast<char *>(::game::CGameSettings::Current());
    if (gs) {
        ((::game::CGameSettings *)gs)->~CGameSettings();
        game_delete(gs);
        ::game::CGameSettings::Current() = NULL;
    }
}

/* new NetGame object (the local game is a network session with one machine) */
static inline void *NewNetGame()
{
    if (::game::net::CNetGame::Current()) {
        CppDeleteObject(::game::net::CNetGame::Current(), 0);
        ::game::net::CNetGame::Current() = NULL;
    }
    void *net  = game_new(0x18);
    ::game::net::CNetGame::Current() = net ? static_cast<::game::net::CNetGame *>(S4R_CNetGame_ctor((::game::net::CNetGame *)net, false)) : NULL;
    return ::game::net::CNetGame::Current();
}

/* Run of the menu states: render the GUI at most every 30 ms (function-static timer) */
static inline void RenderMenu(uint8_t &init, DWORD &last)
{
    if (!(init & 1)) {
        init |= 1;
        last = timeGetTime();
    }
    if (last + 30 < timeGetTime()) {
        last = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
}

static inline void SetGuiModeIfNeeded()
{
    if (!engine::IGfxEngine::Current() || !engine::IGfxEngine::Current()->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
}

static inline void SetTooltip(int param) { engine::IGuiEngine::Current()->SetTooltip(param == -1 ? engine::IGuiEngine::EmptyText() : resources::CTextManager::Current()->GetText(param)); }
static inline void SetTooltipExt(int param) { engine::IGuiEngine::Current()->SetTooltipExt(param == -1 ? engine::IGuiEngine::EmptyText() : resources::CTextManager::Current()->GetText(param)); }

/* the error dialog of the start screens (0x14) in place of `dialog`, with `text` */
static inline void ShowError(int dialog, const char *text)
{
    MSVCP60_Assign(game::SErrorDialogText::Text(), text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(dialog);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}


#endif
