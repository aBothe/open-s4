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
#define g_localAILevel          GAME_VAR(int, 0x007B874C)  /* AI level chosen on dialog 7, saved on leaving */
#define g_localTypeRenderInit   GAME_VAR(uint8_t, 0x007B8752)
#define g_localTypeLastRender   GAME_VAR(DWORD, 0x007B8740)

#define g_campaignMenu_7B44F0   GAME_VAR(int, 0x007B44F0)  /* set to 8 by CStateCampaign3X3, meaning unknown */
#define g_campaignProgress(n)   GAME_VAR(int, 0x007B44F4 + 4 * (n)) /* n = 1..3: missions won per race */
#define g_campaignRenderInit    GAME_VAR(uint8_t, 0x007B4558)
#define g_campaignLastRender    GAME_VAR(DWORD, 0x007B455C)

#define g_briefingIsCampaign    GAME_VAR(uint8_t, 0x007B4424)
#define g_briefingPictureShown  GAME_VAR(uint8_t, 0x007B4425)
#define g_briefingRenderInit    GAME_VAR(uint8_t, 0x007B442A)
#define g_briefingLastRender    GAME_VAR(DWORD, 0x007B43D0)
#define g_briefingTitle         (*(msvc6::MsvcString *)0x007B43DC) /* control 0x814 */
#define g_briefingText          (*(msvc6::MsvcString *)0x007B43EC) /* scrolling text */
#define g_briefingSubtitle      (*(msvc6::MsvcString *)0x007B43FC) /* control 0x815 */
#define g_briefingPictureText   (*(msvc6::MsvcString *)0x007B440C) /* control 0x80A, shown with the picture */
#define g_briefingCampaign      GAME_VAR(int, 0x007B441C)
#define g_briefingMission       GAME_VAR(int, 0x007B4420)
/* std::string formats built by static initializers (0x4C0F20, 0x4C1120), index campaign - 1:
   "Map\Campaign\roman%02i.map"..., "Snd\Campaign\roman%02i.mp3"... */
#define g_campaignMapFormat     ((msvc6::MsvcString *)0x007B4430)
#define g_campaignSpeechFormat  ((msvc6::MsvcString *)0x007B4490)
#define g_briefingImages        ((const int *)0x005FD844)  /* [campaign * 12 + mission] */
/* text ids per campaign (1..4), [mission]: subtitle, text, picture text, title */
#define g_statRenderInit        GAME_VAR(uint8_t, 0x007B4580)
#define g_statLastRender        GAME_VAR(DWORD, 0x007B4584)
#define g_statDetailsOpen       GAME_VAR(int, 0x007B458C)
#define g_statMode_A161B2       GAME_VAR(uint8_t, 0x00A161B2) /* set by the 0xA18 / 0xA19 buttons */
#define g_pObj_653FA8           GAME_VAR(void *, 0x00653FA8)

/* the scrolling text box of the briefing (object at 0xA0A548) */

#define FUN_004e99d0_Crc               ((unsigned (CC_CDECL *)(const void *, int))0x004E99D0)
#define FUN_004d0670                   ((bool (CC_CDECL *)(void))0x004D0670)
#define FUN_0057b320_GetLocalAddress   ((unsigned (CC_THISCALL *)(void *))0x0057B320)
#define FUN_004bdae0_GetPlayerName     ((msvc6::MsvcWString * (CC_CDECL *)(msvc6::MsvcWString *))0x004BDAE0) /* returns std::wstring */
#define FUN_004cf690_DrawMinimap       ((void (CC_CDECL *)(void *, uint16_t *, unsigned, int, int))0x004CF690)
#define FUN_005413e0_InitStatistic     ((void (CC_CDECL *)(void))0x005413E0)
#define FUN_00540cf0_UpdateStatistic   ((void (CC_CDECL *)(void))0x00540CF0)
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

static inline void SetTooltip(int param) { engine::IGuiEngine::Current()->SetTooltip(param == -1 ? g_emptyText : resources::CTextManager::Current()->GetText(param)); }
static inline void SetTooltipExt(int param) { engine::IGuiEngine::Current()->SetTooltipExt(param == -1 ? g_emptyText : resources::CTextManager::Current()->GetText(param)); }

/* the error dialog of the start screens (0x14) in place of `dialog`, with `text` */
static inline void ShowError(int dialog, const char *text)
{
    MSVCP60_Assign(g_networkErrorText, text, (unsigned)strlen(text));
    engine::IGuiEngine::Current()->CloseDialog(dialog);
    engine::IGuiEngine::Current()->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}


#endif
